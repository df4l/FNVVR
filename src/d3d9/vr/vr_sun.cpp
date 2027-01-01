#include "vr_sun.h"
#include "vr_sky_anchor.h"
#include "vr_mesh_reader.h"
#include "../../util/log/log.h"
#include "../../util/util_string.h"
#include <cstring>
#include <chrono>

namespace dxvk {
  void VrSun::visit(uintptr_t obj, const VrSunMap& map, unsigned level) {
    if (!obj || obj==m_hands || obj==m_sky || obj==m_weather || level>48 || m_nodes>=40000) return;
    ++m_nodes;
    if (level && (vrMeshRead<uint32_t>(obj,VrGame::ObjectFlags)&VrGame::ObjectAppCulled)) return;
    auto bound=vrMeshRead<uintptr_t>(obj,VrGame::ObjectWorldBound);
    float radius=bound ? vrMeshRead<float>(bound,12) : 0;
    if (level && radius>0 && !map.overlaps(vrMeshRead<VrVector3>(bound,0),radius)) return;
    if (vrMeshKind(obj,VrGame::NiNodeRtti)) {
      auto node=obj;
      auto name=vrMeshRead<const char*>(node,VrGame::ObjectName);
      if (name && !std::strncmp(name,"Bip01",5)) return;
      auto children=vrMeshRead<const uintptr_t*>(node,VrGame::NodeChildren);
      auto count=vrMeshRead<uint16_t>(node,VrGame::NodeChildCount);
      for (unsigned i=0; children && i<count && m_nodes<40000; ++i)
        visit(children[i],map,level+1);
      return;
    }
    if (!(radius>=std::max(3.f,map.texel))) return;
    if (!vrMeshKind(obj,VrGame::NiGeometryRtti)) return;
    auto geom=obj;
    if (!geom || vrMeshRead<uintptr_t>(geom,VrGame::GeometrySkinInstance)) return;
    if (!vrMeshCasts(geom)) return;
    m_candidates.push_back({geom,radius});
  }

  bool VrSun::gather(const VrSunMap& map) {
    // Revisit live roots each slice. Keep copied vertices and numeric IDs,
    // never dereference a previous frame's candidate pointers.
    m_candidates.clear();
    m_nodes=0;
    vrVisitCells(false,[&](uintptr_t node,bool){visit(node,map,0);});
    if (m_candidates.empty()) {
      m_nodes=0;
      visit(m_root,map,0);
    }
    // Keep architecture ahead of small clutter when a cell exceeds the budget.
    std::stable_sort(m_candidates.begin(),m_candidates.end(),
      [](Candidate a,Candidate b) { return a.radius>b.radius; });
    // Retain at most ~9 MiB of expanded vertices in the 32-bit process.
    for (auto it=m_cache.begin();it!=m_cache.end();) {
      if (m_frame-it->second.stamp>800) {
        m_cachedVertices-=it->second.vertices.size();
        it=m_cache.erase(it);
      } else ++it;
    }
    auto start=std::chrono::steady_clock::now();
    auto& budget=m_remaining;
    unsigned processed=0;
    for (auto item : m_candidates) {
      if (!budget) break;
      if (m_seen.count(item.object)) continue;
      if (processed && (processed>=128 || (processed%4==0 &&
          std::chrono::steady_clock::now()-start>=std::chrono::microseconds(1250)))) return false;
      ++processed;
      m_seen.insert(item.object);
      auto data=vrMeshRead<uintptr_t>(item.object,VrGame::GeometryModelData);
      if (!data) continue;
      auto type=vrMeshType(data);
      if (type!=VrGame::TriShapeDataVtable && type!=VrGame::TriStripsDataVtable) continue;
      auto count=vrMeshRead<uint16_t>(data,VrGame::GeometryDataVertexCount);
      auto points=vrMeshRead<uintptr_t>(data,VrGame::GeometryDataVertices);
      auto triangles=vrMeshRead<uint16_t>(data,VrGame::GeometryTriangleCount);
      auto indices=vrMeshIndices(data,type,triangles);
      if (!triangles || count<3 || triangles>budget) continue;
      auto t=vrMeshRead<std::array<float,13>>(item.object,VrGame::ObjectWorldRotation);
      auto it=m_cache.find(item.object);
      if (it!=m_cache.end()) {
        auto& mesh=it->second;
        if (mesh.data==data && mesh.points==points && mesh.indices==indices &&
            mesh.count==count && mesh.triangles==triangles && mesh.transform==t) {
          m_vertices.insert(m_vertices.end(),mesh.vertices.begin(),mesh.vertices.end());
          mesh.stamp=m_frame;
          budget-=triangles;
          if (!budget) break;
          continue;
        }
        m_cachedVertices-=mesh.vertices.size();
        m_cache.erase(it);
      }
      size_t first=m_vertices.size();
      if (vrReadTriangles(data,type,count,points,triangles,indices,t,m_points,[](VrVector3){},
          [&](unsigned a,unsigned b,unsigned c) {
            m_vertices.push_back(m_points[a]);
            m_vertices.push_back(m_points[b]);
            m_vertices.push_back(m_points[c]);
          })) {
        budget-=triangles;
        size_t length=m_vertices.size()-first;
        if (length && m_cachedVertices+length<=720000 && m_cache.size()<4096) {
          auto& mesh=m_cache[item.object];
          mesh.data=data;
          mesh.points=points;
          mesh.indices=indices;
          mesh.count=count;
          mesh.triangles=triangles;
          mesh.transform=t;
          mesh.stamp=m_frame;
          mesh.vertices.assign(m_vertices.begin()+first,m_vertices.end());
          m_cachedVertices+=length;
        }
      }
      if (!budget) break;
    }
    return true;
  }

  bool VrSun::render(IDirect3DDevice9* d, Cascade& c, UINT size) {
    constexpr auto format=D3DFORMAT(MAKEFOURCC('I','N','T','Z'));
    if (!m_dummy && FAILED(d->CreateRenderTarget(size,size,D3DFMT_X8R8G8B8,D3DMULTISAMPLE_NONE,
        0,FALSE,&m_dummy,nullptr))) return false;
    if (!c.texture && (FAILED(d->CreateTexture(size,size,1,D3DUSAGE_DEPTHSTENCIL,format,
        D3DPOOL_DEFAULT,&c.texture,nullptr)) || FAILED(c.texture->GetSurfaceLevel(0,&c.depth)))) return false;
    D3DMATRIX identity={}, projection={};
    for (int i=0;i<4;i++) {
      identity.m[i][i]=1;
      for (int j=0;j<3;j++) projection.m[i][j]=c.map.row[j][i];
    }
    projection.m[3][3]=1;
    D3DVIEWPORT9 vp={0,0,size,size,0,1};
    for (DWORD i=3;i<6;i++) d->SetTexture(i,nullptr);
    if (FAILED(d->SetRenderTarget(0,m_dummy.ptr())) || FAILED(d->SetDepthStencilSurface(c.depth.ptr()))
     || FAILED(d->SetViewport(&vp)) || FAILED(d->Clear(0,nullptr,D3DCLEAR_ZBUFFER,0,1.f,0))
     || FAILED(d->SetVertexShader(nullptr)) || FAILED(d->SetPixelShader(nullptr))
     || FAILED(d->SetFVF(D3DFVF_XYZ)) || FAILED(d->SetTransform(D3DTS_WORLD,&identity))
     || FAILED(d->SetTransform(D3DTS_VIEW,&identity)) || FAILED(d->SetTransform(D3DTS_PROJECTION,&projection))) return false;
    d->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);
    d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);
    d->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_DISABLE);
    d->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
    d->SetRenderState(D3DRS_VERTEXBLEND,D3DVBF_DISABLE);
    d->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE,FALSE);
    d->SetRenderState(D3DRS_CLIPPING,TRUE);
    d->SetRenderState(D3DRS_COLORWRITEENABLE,0);
    d->SetRenderState(D3DRS_ZENABLE,D3DZB_TRUE);
    d->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
    d->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESS);
    d->SetRenderState(D3DRS_DEPTHBIAS,0);
    float slope=1.5f;
    DWORD bits;
    std::memcpy(&bits,&slope,sizeof(bits));
    d->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS,bits);
    for (size_t i=0;i<m_vertices.size();) {
      auto n=std::min<size_t>(60000,m_vertices.size()-i);
      if (FAILED(d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,UINT(n/3),m_vertices.data()+i,sizeof(VrVector3)))) return false;
      i+=n;
    }
    return true;
  }

  void VrSun::update(IDirect3DDevice9* d, unsigned frame, VrVector3 centre, float range, UINT size, double aoMs) {
    if (m_failed || frame==m_frame) return;
    m_frame=frame;
    m_strength=0;
    if (frame==90 || frame%900==0) {
      Logger::info(str::format("VR: sun size ",size,", map rebuilds ",m_rebuilds,
        ", active frames ",m_rendered,", CPU ms/rebuild ",m_rebuildMs/std::max(1u,m_rebuilds),
        ", slices ",m_slices,", CPU peak ms/slice ",m_peakMs));
      m_slices=0; m_peakMs=0;
      m_rebuilds=m_rendered=0;
      m_rebuildMs=0;
    }
    auto root=vrMeshRead<uintptr_t>(VrGame::ShadowSceneNodes,0);
    auto player=vrMeshRead<uintptr_t>(VrGame::Player,0);
    auto cell=player ? vrMeshRead<uintptr_t>(player,0x40) : 0; // TESObjectREFR::parentCell
    // TESObjectCELL::cellFlags bit 0 is interior. World space changes invalidate all cascades.
    auto world=cell && !(vrMeshRead<uint8_t>(cell,0x24)&1) ? vrMeshRead<uintptr_t>(cell,0xC0) : 0;
    if (world!=m_world || root!=m_root) m_direction={};
    auto sun=m_direction.sample(VrSunMap::unit(VrSkyAnchor::sunVector()));
    if (!world || !root || sun.z<=.025f || !(range>0) || !std::isfinite(range)) {
      m_world=0;
      return;
    }
    if (root!=m_root || world!=m_world) {
      for (auto& c:m_maps) { c.stamp=c.retry=0; c.weight=0; }
      m_next=0;
      m_build=3;
      m_budget={};
      m_cache.clear();
      m_cachedVertices=0;
    }
    m_world=world;
    m_root=root;
    m_hands=vrMeshRead<uintptr_t>(player,VrGame::PlayerFirstPersonRoot);
    m_sky=vrMeshRead<uintptr_t>(VrGame::SkyRoot,0);
    m_weather=vrMeshRead<uintptr_t>(VrGame::WeatherRoot,0);
    // Overlap leaves space for camera motion and a smooth transition.
    float radii[3];
    for (unsigned i=0;i<3;i++) radii[i]=range*VrSunMap::radii[i];
    // Build the far map first so it can fill both nearer splits during
    // startup, teleportation or a time jump. Budget one map per pair.
    unsigned urgent=3;
    for (unsigned i=0;i<3;i++)
      if (!m_maps[i].stamp || !m_maps[i].map.covers(centre,sun,radii[i])) urgent=i;
    if (m_build<3 && (!m_buildMap.covers(centre,sun,radii[m_build]) ||
        (urgent<3 && urgent>m_build))) m_build=3;
    bool permitted=m_budget.allow(frame,aoMs,urgent==2);
    for (unsigned j=0;permitted && j<3;j++) {
      unsigned i=m_build<3 ? m_build : urgent<3 ? urgent : (m_next+j)%3;
      auto& c=m_maps[i];
      if (m_build==3 && urgent==3 && (frame<c.retry || (frame-c.stamp<540 && !c.map.stale(centre,sun,radii[i])))) continue;
      auto start=std::chrono::steady_clock::now();
      auto charge=[&] {
        double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        m_budget.spent(frame,ms);
        m_peakMs=std::max(m_peakMs,ms);
        m_rebuildMs+=ms;
        ++m_slices;
      };
      if (m_build==3) {
        m_build=i;
        m_buildMap.setup(centre,c.stamp ? vrSunBasis(c.map.light,sun) : sun,radii[i],size);
        m_vertices.clear();
        m_seen.clear();
        m_remaining=240000;
      }
      if (!gather(m_buildMap)) {
        charge();
        break;
      }
      m_build=3;
      // Do not clear a usable map on a transient streaming miss.
      if (m_vertices.empty() && c.stamp && c.map.covers(centre,sun,radii[i])
          && frame-c.stamp<600) {
        charge();
        c.retry=frame+30;
        m_next=(i+1)%3;
        break;
      }
      c.map=m_buildMap;
      bool ok=render(d,c,size);
      d->SetDepthStencilSurface(nullptr);
      d->SetRenderState(D3DRS_ZENABLE,FALSE);
      d->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
      d->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS,0);
      d->SetRenderState(D3DRS_COLORWRITEENABLE,7);
      if (!ok) {
        Logger::warn("VR: sun depth pass failed, continuing with AO only");
        m_failed=true;
        return;
      }
      if (!c.stamp || (m_vertices.empty() && frame-c.stamp>=180)) Logger::info(str::format("VR: sun cascade ",i," size ",size,
        " radius ",radii[i]," nodes ",m_nodes," candidates ",m_candidates.size()," triangles ",m_vertices.size()/3));
      ++m_rebuilds;
      charge();
      c.stamp=frame;
      c.retry=0;
      m_next=(i+1)%3;
      break;
    }
    unsigned source=3;
    for (int i=2;i>=0;--i) {
      auto& c=m_maps[i];
      if (c.stamp && (c.map.covers(centre,sun,radii[i]) ||
          (i==2 && c.map.partialFar(centre,sun,radii[i])))) {
        source=i;
        // On late refreshes ease back from the coarser map over several
        // stereo pairs. A normal in-coverage refresh stays fully weighted.
        c.weight=i==2 ? 1.f : std::min(c.weight+.125f,c.map.weight(centre,sun));
      } else c.weight=0;
      if (source==3) return;
      m_source[i]=source;
    }
    ++m_rendered;
    m_strength=std::clamp((sun.z-.025f)/.14f,0.f,1.f);
  }

  bool VrSun::bind(IDirect3DDevice9* d, VrVector3 eye, UINT size, float opacity) {
    float params[]={m_strength*opacity,1.f/std::max(size,1u),VrSunMap::splits[0],VrSunMap::splits[1]};
    if (FAILED(d->SetPixelShaderConstantF(10,params,1))) return false;
    if (!m_strength) return true;
    for (unsigned i=0;i<3;i++) {
      auto& c=m_maps[m_source[i]];
      float rows[4][4]={};
      for (int j=0;j<3;j++) {
        std::copy_n(c.map.row[j],3,rows[j]);
        rows[j][3]=VrSunMap::project(c.map.row[j],eye);
      }
      auto bias=c.map.bias();
      std::copy(bias.begin(),bias.end(),rows[3]);
      rows[3][3]=m_maps[i].weight;
      DWORD slot=3+i;
      d->SetSamplerState(slot,D3DSAMP_MINFILTER,D3DTEXF_POINT);
      d->SetSamplerState(slot,D3DSAMP_MAGFILTER,D3DTEXF_POINT);
      d->SetSamplerState(slot,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
      d->SetSamplerState(slot,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);
      d->SetSamplerState(slot,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
      d->SetSamplerState(slot,D3DSAMP_SRGBTEXTURE,FALSE);
      d->SetSamplerState(slot,D3DSAMP_MAXMIPLEVEL,0);
      if (FAILED(d->SetTexture(slot,c.texture.ptr()))
       || FAILED(d->SetPixelShaderConstantF(11+4*i,rows[0],4))) return false;
    }
    return true;
  }
}
