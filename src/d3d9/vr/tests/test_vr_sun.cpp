#include "test.h"
#include "../vr_sun_math.h"
#include "../vr_shadow_material.h"

using namespace dxvk;

TEST_CASE(sun_wall_casts_onto_ground_outside_eye_frustum) {
  VrSunMap m;
  m.setup({0,0,0},{1,0,1},500.f,1024);
  VrVector3 roof={500,0,500},ground={0,0,0};
  CHECK(m.overlaps(roof,5));
  CHECK(!m.overlaps({0,800,0},5));
  for (int i=0;i<2;++i)
    CHECK_NEAR(m.project(m.row[i],roof),m.project(m.row[i],ground),1e-5f);
  CHECK(m.project(m.row[2],roof)<m.project(m.row[2],ground));
  m.setup({},{-1,0,1},500.f,1024);
  CHECK(!m.overlaps(roof,5));
}

TEST_CASE(sun_each_eye_reconstructs_same_light_coordinates) {
  VrSunMap m;
  VrVector3 centre={38550,-30000,620};
  m.setup(centre,{-.35f,.2f,.9f},160.f,2048);
  VrVector3 wall={38560,-29950,645};
  for (float offset:{-2.f,2.f}) {
    VrVector3 eye={centre.x+offset,centre.y,centre.z};
    VrVector3 delta={wall.x-eye.x,wall.y-eye.y,wall.z-eye.z};
    for (auto& row:m.row) {
      float result=m.project(row,eye)+delta.x*row[0]+delta.y*row[1]+delta.z*row[2];
      CHECK_NEAR(result,m.project(row,wall),.00005f);
    }
  }
}

TEST_CASE(sun_stable_cache_and_texel_snap) {
  for (unsigned size:{512u,1024u,2048u}) {
    VrSunMap a,b;
    a.setup({},{0,0,1},512,size);
    b.setup({a.texel*.3f,0,0},{0,0,1},512,size);
    CHECK_NEAR(a.row[0][3],b.row[0][3],1e-6f);
    CHECK(!a.stale({10,0,0},{0,0,1},512));
    CHECK(a.stale({45,0,0},{0,0,1},512));
    CHECK(a.stale({},{1,0,0},512));
    CHECK(a.stale({},{0,0,1},1024));
    CHECK_NEAR(a.project(a.row[2],{}),.5f,1e-6f);
  }
  CHECK_NEAR(VrSunMap::unit({}).z,0.f,1e-6f);
}

TEST_CASE(sun_cascades_cover_blends_with_camera_drift) {
  for (float range:{400.f,2000.f,8000.f}) {
    for (int i=0;i<3;i++) {
      VrSunMap m;
      m.setup({},{0,0,1},range*VrSunMap::radii[i],128);
      CHECK(m.overlaps({range*VrSunMap::splits[i]+m.radius*.12f+m.texel,0,0},0));
    }
  }
}

TEST_CASE(sun_missing_glare_is_bounded_and_night_is_immediate) {
  VrSunDirection sun;
  CHECK(sun.sample({0,0,1}).z==1);
  for (int i=0;i<8;i++) CHECK(sun.sample({}).z==1);
  CHECK(sun.sample({}).z==0);
  CHECK(sun.sample({0,0,1}).z==1);
  CHECK(sun.sample({0,0,-1}).z==-1);
}

TEST_CASE(sun_refresh_margin_keeps_usable_maps_and_rejects_teleports) {
  VrSunMap m;
  m.setup({},{0,0,1},160,1024);
  CHECK(m.stale({16,0,0},{0,0,1},160));
  CHECK(m.covers({16,0,0},{0,0,1},160));
  CHECK(!m.covers({640,0,0},{0,0,1},160));
  CHECK(!m.covers({},{0,0,1},320));
  CHECK(!m.covers({},{1,0,0},160));
  CHECK(!m.stale({},VrSunMap::unit({.003f,0,1}),160));
}

TEST_CASE(sun_budget_defers_optional_updates_but_keeps_coverage) {
  VrSunBudget b;
  b.spent(20,3.2);
  CHECK(!b.allow(21,0,false));
  CHECK(b.allow(21,3,true));
  CHECK(!b.allow(26,3,false));
  CHECK(b.allow(26,0,false));
  CHECK(b.allow(30,4,false));
  b.spent(31,80.);
  CHECK(b.allow(43,0,false));
}

TEST_CASE(shadow_collectors_reject_cutout_and_vegetation_cards) {
  for (auto type : {4u,6u,11u,24u}) CHECK(!vrOpaqueCaster(type,0));
  for (auto type : {0u,1u,8u,10u,12u}) {
    CHECK(vrOpaqueCaster(type,0));
    CHECK(!vrOpaqueCaster(type,1));
    CHECK(!vrOpaqueCaster(type,0x200));
  }
}

TEST_CASE(sun_drift_keeps_the_same_basis_and_depth_grid) {
  VrSunMap a,b;
  a.setup({},{0,0,1},512,1024);
  auto light=vrSunBasis(a.light,VrSunMap::unit({.003f,0,1}));
  b.setup({.25f,.25f,.25f},light,512,1024);
  for (int i=0;i<3;i++) for (int j=0;j<4;j++)
    CHECK_NEAR(a.row[i][j],b.row[i][j],1e-7f);
  CHECK(vrSunBasis(a.light,{1,0,0}).x==1);
}

TEST_CASE(sun_split_loses_weight_before_coverage_expires) {
  VrSunMap m;
  m.setup({},{0,0,1},1000,1024);
  CHECK(m.weight({80,0,0},m.light)==1);
  float last=1;
  for (int i=81;i<=120;++i) {
    auto w=m.weight({float(i),0,0},m.light);
    CHECK(w<=last && last-w<.05f);
    last=w;
  }
  CHECK_NEAR(last,0.f,.00001f);
  CHECK(m.weight({},{1,0,0})==0);
}

TEST_CASE(sun_receiver_bias_scales_with_texel_and_slope) {
  for (auto size : {512u,1024u,2048u}) for (auto r : VrSunMap::radii) {
    VrSunMap m;
    m.setup({},{0,0,1},960*r,size);
    auto bias=m.bias();
    auto depth=m.texel/(2*m.reach);
    CHECK_NEAR(depth*bias[2],2.f,1e-5f);
    for (float slope : {0.f,1.f,2.f,5.f}) {
      float threshold=bias[0]+slope*bias[1];
      CHECK(threshold>depth*(.5f+.75f*slope));
      CHECK(threshold<depth*(1.f+slope));
    }
  }
}

TEST_CASE(sun_late_far_rebuild_preserves_local_coverage_only) {
  VrSunMap m;
  m.setup({},{0,0,1},1180,512);
  VrVector3 moved={260,0,0};
  CHECK(!m.covers(moved,m.light,1180));
  CHECK(m.partialFar(moved,m.light,1180));
  CHECK(m.overlaps(moved,0));
  CHECK(!m.partialFar({400,0,0},m.light,1180));
  CHECK(!m.partialFar(moved,m.light,2360));
  CHECK(!m.partialFar(moved,{1,0,0},1180));
}
