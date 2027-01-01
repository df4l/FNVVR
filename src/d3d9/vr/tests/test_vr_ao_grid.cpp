#include "test.h"
#include "../vr_ao_grid.h"
#include "../vr_ao_worker.h"
#include "../vr_mesh_positions.h"
#include <algorithm>
#include <cmath>

using namespace dxvk;

namespace {
  uint8_t sample(const VrAoGrid& g, VrVector3 p) {
    auto t=g.local(p);
    return g.density[int(t.x)+g.side*(int(t.y)+g.side*int(t.z))];
  }
}

TEST_CASE(world_ao_shared_grid_stays_fixed_for_both_eyes) {
  VrAoGrid g;
  for (int resolution : {512,1024,2048}) {
    CHECK(g.begin({-2,0,0},resolution));
    auto p=g.local({18,9,4});
    CHECK(!g.begin({2,0,0},resolution));
    auto q=g.local({18,9,4});
    CHECK(p.x==q.x && p.y==q.y && p.z==q.z);
    CHECK(g.begin({100,0,0},resolution));
    float delta=g.local({18,9,4}).x-p.x;
    CHECK_NEAR(delta,std::round(delta),0.0001f);
  }
}

TEST_CASE(world_ao_static_wall_preserves_open_door) {
  VrAoGrid g;
  g.begin({},1024);
  VrAoGrid::Cells mesh;
  for (float x : {-90.f,30.f}) {
    g.triangle({x,0,-60},{x+60,0,-60},{x,0,60},mesh);
    g.triangle({x+60,0,-60},{x+60,0,60},{x,0,60},mesh);
  }
  g.stamp(mesh);
  CHECK(sample(g,{-55,0,0})==255);
  CHECK(sample(g,{55,0,0})==255);
  CHECK(sample(g,{0,0,0})==0);
  CHECK(sample(g,{55,20,0})==0);
  g.begin({},1024);
  CHECK(sample(g,{55,0,0})==0);
  g.stamp(mesh);
  CHECK(sample(g,{55,0,0})==255);
}

TEST_CASE(world_ao_bone_motion_leaves_no_history) {
  VrAoGrid g;
  g.begin({},1024);
  g.sphere({2,2,2},6);
  CHECK(sample(g,{2,2,2})==255);
  g.begin({},1024);
  g.sphere({32,2,2},6);
  CHECK(sample(g,{2,2,2})==0);
  CHECK(sample(g,{32,2,2})==255);
}

TEST_CASE(world_ao_rejects_degenerate_and_out_of_range_faces) {
  VrAoGrid g;
  g.begin({},2048);
  VrAoGrid::Cells cells;
  g.triangle({},{},{},cells);
  g.triangle({500,1,1},{500,5,6},{500,6,6},cells);
  g.triangle({NAN,0,0},{4,5,6},{6,5,4},cells);
  CHECK(cells.empty());
  g.triangle({-500,-500,0},{500,-500,0},{0,500,0},cells);
  g.stamp(cells);
  CHECK(sample(g,{0,0,0})==255);
  CHECK(sample(g,{0,0,10})==0);
}

TEST_CASE(world_ao_rebases_static_mesh_without_a_duplicate) {
  VrAoGrid g;
  g.begin({},1024);
  VrAoGrid::Cells mesh;
  g.triangle({-12,-12,0},{12,-12,0},{0,16,0},mesh);
  auto origin=g.origin;
  g.begin({65,-32,0},1024);
  g.rebase(mesh,origin);
  g.stamp(mesh);
  CHECK(sample(g,{0,0,0})==255);
  CHECK(sample(g,{65,-32,0})==0);
  origin=g.origin;
  g.begin({-1000,0,0},1024);
  g.rebase(mesh,origin);
  CHECK(mesh.empty());
}

// CPU reference for a floor receiver. The view and its frustum are not
// inputs: a nearby wall still occludes after it leaves the eye's viewport.
TEST_CASE(world_ao_contact_without_projected_silhouettes) {
  VrAoGrid g;
  for (int quality : {512,1024,2048}) {
    g.begin({},quality);
    int dirs=quality==512?4:quality==1024?6:8;
    auto density = [&](float x,float y,float z) {
      auto cell=g.local({x,y,z});
      float sum=0;
      for (int i=0;i<8;i++) {
        auto tap=[&](float a,int mask) {return int(std::floor(a-.5f)) + int((i&mask)!=0);};
        int a=tap(cell.x,1),b=tap(cell.y,2),c=tap(cell.z,4);
        auto weight=[](float p,int k){return 1.f-std::abs(p-k-.5f);};
        sum+=weight(cell.x,a)*weight(cell.y,b)*weight(cell.z,c)
            *g.density[a+g.side*(b+g.side*c)]/255.f;
      }
      return sum;
    };
    auto occlusion=[&](float x) {
      float sum=0;
      for (int i=0;i<dirs;++i) {
        float a=(i+.25f)*6.28318530718f/dirs;
        float u=std::cos(a)*g.pitch, v=std::sin(a)*g.pitch;
        sum+=std::max({density(x+1.15f*u,1.15f*v,1.55f*g.pitch),
          .8f*density(x+2.35f*u,2.35f*v,1.85f*g.pitch),
          .55f*density(x+3.8f*u,3.8f*v,2.35f*g.pitch)});
      }
      float mean=sum/dirs;
      return VrAoRange::Strength*std::min(.30f,.65f*mean*(1.60f-.60f*mean));
    };
    VrAoGrid::Cells mesh;
    g.triangle({-120,-120,0},{120,-120,0},{0,120,0},mesh);
    g.stamp(mesh);
    CHECK_NEAR(occlusion(-6),0.f,.001f);
    mesh.clear();
    g.triangle({0,-90,0},{0,90,0},{0,0,90},mesh);
    g.stamp(mesh);
    CHECK(occlusion(-g.pitch)>.15f);
    CHECK(occlusion(-2*g.pitch)>.08f);
    CHECK_NEAR(occlusion(-45),0.f,.001f);
  }
}

TEST_CASE(world_ao_links_adjacent_bones_only) {
  VrAoGrid g;
  g.begin({},1024);
  g.limb({-10,2,2},{14,2,2},4);
  CHECK(sample(g,{2,2,2})==255);
  g.begin({},1024);
  g.limb({-80,2,2},{84,2,2},4);
  CHECK(sample(g,{2,2,2})==0);
}

TEST_CASE(world_ao_shadow_fade_and_strength) {
  auto fade = [](VrAoRange r, float d) {
    return std::clamp((r.end-d)/std::max(r.end-r.start,1e-5f),0.f,1.f);
  };
  auto r = VrAoRange::fromShadows(3500,200);
  CHECK_NEAR(fade(r,3400),1.f,1e-5f);
  CHECK_NEAR(fade(r,3600),.5f,1e-5f);
  CHECK_NEAR(fade(r,3700),0.f,1e-5f);
  CHECK_NEAR(fade(VrAoRange::fromShadows(500,0),499),1.f,1e-5f);
  CHECK_NEAR(fade(VrAoRange::fromShadows(500,0),500),0.f,1e-5f);
  CHECK_NEAR(VrAoRange::fromShadows(NAN,-1).end,400.f,1e-5f);
  CHECK_NEAR(.30f*VrAoRange::Strength,.90f,1e-5f);
}

// Scalar reference for one ray on a front-facing plane. Heights are
// measured toward the eye in fractions of the sampling span.
TEST_CASE(world_ao_depth_contact_rejects_detached_layers) {
  auto ray = [](float depth, float a, float b, float c) {
    float span = std::max(6.f*depth*.001f,std::min(18.f+depth*.012f,depth*.055f));
    auto smooth = [](float x) {
      x=std::clamp(x,0.f,1.f);
      return x*x*(3.f-2.f*x);
    };
    auto contact = [&](float t,float h) {
      float x=t*(depth-h*span)/depth;
      return std::max(0.f,h/std::sqrt(x*x+h*h)-.08f)*(1.f-smooth(std::abs(h)/t-1.f));
    };
    float jump=std::max({std::abs(a),std::abs(b-a),std::abs(c-b)});
    float ramp=smooth((c-b-.008f)/.112f);
    return (1.f-smooth((jump-.42f)/.4f))*ramp*
      std::min(std::max(contact(.33f,a),contact(.67f,b)),contact(1.f,c));
  };
  for (float z : {120.f,600.f,3400.f,8000.f}) {
    CHECK(ray(z,0,.2f,.5f)>.18f);
    CHECK_NEAR(ray(z,0,0,0),0.f,1e-5f);
    CHECK_NEAR(ray(z,0,.3f,.3f),0.f,1e-5f);
    CHECK_NEAR(ray(z,0,0,.3f),0.f,1e-5f);
    CHECK_NEAR(ray(z,0,1.5f,2.f),0.f,1e-5f);
  }
}


TEST_CASE(world_ao_packed_vertices_populate_the_grid) {
  struct Packed { VrVector3 p; uint32_t colour; float uv[2]; };
  Packed mesh[]={{{-24,-24,0},0,{}},{{24,-24,0},0,{}},{{0,24,0},0,{}}};
  std::vector<VrVector3> points;
  auto unpack=[&] { return vrUnpackPositions(reinterpret_cast<const uint8_t*>(mesh),3,sizeof(Packed),{},36,points); };
  CHECK(unpack());
  VrAoGrid grid;
  grid.begin({},1024);
  VrAoGrid::Cells occupied;
  grid.triangle(points[0],points[1],points[2],occupied);
  CHECK(!occupied.empty());
  grid.stamp(occupied);
  CHECK(sample(grid,{0,0,0})>0);
  mesh[1].p.x=2000;
  CHECK(!unpack());
  mesh[1].p.x=NAN;
  CHECK(!unpack());
  for (auto& vertex:mesh) vertex.p={};
  CHECK(!unpack());
}

TEST_CASE(world_ao_volume_refresh_respects_movement_and_scene_changes) {
  VrAoRefresh r;
  CHECK(r.due(1,1,2,{},false));
  r={10,1,2,{}};
  CHECK(!r.due(11,1,2,{1,0,0},true));
  CHECK(!r.due(12,1,2,{},false));
  CHECK(r.due(12,1,2,{},true));
  CHECK(r.due(13,1,2,{},false));
  CHECK(r.due(11,1,2,{16,0,0},false));
  CHECK(r.due(11,3,2,{},false));
  CHECK(r.due(11,1,3,{},false));
}

TEST_CASE(world_ao_distance_150_covers_full_range_and_both_eyes) {
  for (int quality : {512,1024,2048}) {
    VrAoGrid fine, coarse;
    fine.begin({}, quality);
    float end=1200.f*1.5f;
    coarse.begin({},quality,end);
    CHECK_NEAR(fine.pitch*fine.side,448.f,0.001f);
    CHECK(fine.blendEnd() > 0);
    CHECK(fine.blendEnd()+16.f+4.f*fine.pitch+6.f*fine.pitch < 224.f);
    float travel=3.f*coarse.pitch;
    for (float sign : {-1.f,1.f}) {
      float eye=sign*3.99f*coarse.pitch;
      coarse.begin({eye,0,0},quality,end);
      float target=eye+sign*(end+travel);
      auto p=coarse.local({target,0,0});
      CHECK(p.x>4.f && p.x<coarse.side-4.f);
      auto l=coarse.local({eye-2,0,0});
      auto r=coarse.local({eye+2,0,0});
      CHECK_NEAR(l.x+(target-eye+2)/coarse.pitch,r.x+(target-eye-2)/coarse.pitch,.0001f);
    }
  }
}

TEST_CASE(world_ao_far_wall_and_live_distance_change) {
  VrAoGrid g;
  VrAoGrid::Cells mesh;
  g.begin({},1024,1800);
  g.triangle({1500,-120,-100},{1500,120,-100},{1500,0,120},mesh);
  g.stamp(mesh);
  CHECK(sample(g,{1500,0,0})==255);
  float old=g.pitch;
  CHECK(g.begin({},1024,2400));
  CHECK(g.pitch>old);
  CHECK(sample(g,{1500,0,0})==0);
  CHECK(!g.begin({},1024,2400));
}


TEST_CASE(world_ao_worker_publishes_only_complete_snapshots) {
  VrAoShape wall;
  VrAoGrid shown;
  VrAoWorker worker;
  wall.triangles={{-24,-24,0},{24,-24,0},{0,24,0}};
  auto& batch=worker.job;
  batch.shapes.push_back(&wall);
  for(int i=0;i<4;i++) {
    batch.oldOrigin=shown.origin;
    batch.grid.begin({i>=2 ? 64.f : 0.f,0,0},512,0,false);
    batch.moved=i==2;
    if (i==3) batch.bones.push_back({{64,0,40},{},9,0});
    worker.submit(shown);
    if (i) CHECK(sample(shown,{0,0,0})==255);
    auto limit=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while (!worker.take()) {
      if(std::chrono::steady_clock::now()>limit) { CHECK(false); return; }
      std::this_thread::yield();
    }
    CHECK(batch.changed==(i!=1));
    std::swap(shown,batch.grid);
    CHECK(sample(shown,{0,0,0})==255);
    CHECK(sample(shown,{64,0,40})==(i==3 ? 255 : 0));
    CHECK(wall.triangles.empty());
  }
}

TEST_CASE(world_ao_worker_shutdown_with_queued_copy) {
  VrAoShape shape;
  VrAoGrid shown;
  for(int i=0;i<8;i++) {
    VrAoWorker worker;
    worker.job.grid.begin({},512,0,false);
    worker.job.shapes.push_back(&shape);
    worker.submit(shown);
  }
  CHECK(shown.density.empty());
}

TEST_CASE(screen_ao_far_ramp_keeps_distinct_taps_at_all_qualities) {
  for (int quality : {512,1024,2048}) {
    for (float z : {900.f,1800.f,3600.f}) {
      float eyePixel=z*2.f/2688.f, aoPixel=z*2.f/quality;
      float radius=std::max({6.f*eyePixel,3.f*aoPixel,std::min(18.f+z*.012f,z*.055f)});
      CHECK(radius>18.f);
      CHECK(radius>=3.f*aoPixel);
      CHECK(.33f*radius>eyePixel);
    }
  }
}

TEST_CASE(screen_ao_resolve_keeps_slopes_without_leaking_detached_depth) {
  for (int quality : {512,1024,2048}) {
    float sigma=std::clamp(1.25f*2.f/quality,.003f,.006f);
    auto weight=[&](float difference) {
      float x=difference/sigma;
      return std::exp2(-x*x);
    };
    CHECK(weight(2.f/quality)>.5f);
    CHECK(weight(.03f)<1e-6f);
  }
}

TEST_CASE(ao_cache_rejects_stale_stamps) {
  VrAoBatch batch;
  VrAoShape wall;
  batch.shapes.push_back(&wall);
  CHECK(batch.canReuse(false,false,0,1));
  CHECK(!batch.canReuse(true,false,0,1));
  CHECK(!batch.canReuse(false,true,0,1));
  CHECK(!batch.canReuse(false,false,1,1));
  CHECK(!batch.canReuse(false,false,0,2));
  batch.moved=true;
  CHECK(!batch.canReuse(false,false,0,1));
  batch.moved=false;
  batch.bones.push_back({{},{},4,0});
  CHECK(!batch.canReuse(false,false,0,1));
}

TEST_CASE(ao_grid_counts_each_occupied_voxel_once) {
  VrAoGrid grid;
  for (int quality : {512,1024,2048}) {
    grid.begin({},quality);
    CHECK(grid.occupied==0);
    grid.stamp({1,1,2});
    CHECK(grid.occupied==2);
    grid.sphere({},8);
    grid.sphere({},6);
    grid.limb({},{15,0,0},5);
    size_t count=0;
    for (auto v:grid.density) count+=v!=0;
    CHECK(grid.occupied==count);
  }
}
