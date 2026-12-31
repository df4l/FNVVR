#include "vr_ao_scene.h"
#include "vr_game_nodes.h"
#include "vr_game_memory.h"
#include <algorithm>
#include <cstring>
#include <cmath>

namespace dxvk {
  namespace {
    template<class T> T read(uintptr_t object, uintptr_t offset) {
      return *reinterpret_cast<const T*>(object+offset);
    }

    constexpr unsigned TriangleBudget = 48000;

    float boneRadius(const char* name) {
      if (!name || std::strncmp(name,"Bip01 ",6)) return 0;
      name += 6;
      if (!std::strcmp(name,"Head")) return 6;
      if (!std::strcmp(name,"Pelvis") || !std::strcmp(name,"Spine")
       || !std::strcmp(name,"Spine1") || !std::strcmp(name,"Spine2")) return 9;
      if ((*name=='L' || *name=='R') && name[1]==' ') {
        name+=2;
        if (!std::strcmp(name,"Foot") || !std::strcmp(name,"Calf")) return 5;
        if (!std::strcmp(name,"Thigh")) return 6;
        if (!std::strcmp(name,"Hand") || !std::strcmp(name,"Forearm")
         || !std::strcmp(name,"UpperArm")) return 4;
      }
      return 0;
    }
  }

  void VrAoScene::update(VrVector3 eye, int resolution) {
    auto root = read<uintptr_t>(VrGame::ShadowSceneNodes,0);
    const auto oldOrigin = grid.origin;
    const int oldSide = grid.side;
    bool moved = grid.begin(eye,resolution);
    if (oldSide != grid.side || root != m_root) m_cache.clear();
    else if (moved) {
      for (auto& pair : m_cache) {
        Mesh& mesh=pair.second;
        size_t size=mesh.cells.size();
        grid.rebase(mesh.cells,oldOrigin);
        mesh.refresh |= mesh.clipped || size!=mesh.cells.size();
      }
    }
    m_root = root;
    auto player = read<uintptr_t>(VrGame::Player,0);
    m_hands = player ? read<uintptr_t>(player,VrGame::PlayerFirstPersonRoot) : 0;
    m_nodes = m_triangles = 0;
    visit(root,0);
    for (auto it=m_cache.begin(); it!=m_cache.end();) {
      if (!it->second.seen) it=m_cache.erase(it);
      else {
        it->second.seen=false;
        ++it;
      }
    }
  }

  void VrAoScene::visit(uintptr_t obj, unsigned depth) {
    if (!obj || obj==m_hands || depth>48 || m_nodes>=20000) return;
    ++m_nodes;
    if (read<uint32_t>(obj,VrGame::ObjectFlags)&VrGame::ObjectAppCulled) return;
    auto bound=read<uintptr_t>(obj,VrGame::ObjectWorldBound);
    if (depth>1 && bound) {
      float radius=read<float>(bound,12);
      if (radius>0 && !grid.overlaps(read<VrVector3>(bound,0),radius)) return;
    }
    if (auto node=vrGameAsNode(obj)) {
      float radius=boneRadius(read<const char*>(node,VrGame::ObjectName));
      if (radius>0) {
        auto joint=read<VrVector3>(node,VrGame::ObjectWorldTranslation);
        grid.sphere(joint,radius);
        // Link neighbouring joints without bridging unrelated attachments.
        auto parent=read<uintptr_t>(node,VrGame::ObjectParent);
        if (parent) {
          float other=boneRadius(read<const char*>(parent,VrGame::ObjectName));
          auto start=read<VrVector3>(parent,VrGame::ObjectWorldTranslation);
          if (other>0) grid.limb(start,joint,std::min(other,radius));
        }
      }
      auto children=read<const uintptr_t*>(node,VrGame::NodeChildren);
      auto count=read<uint16_t>(node,VrGame::NodeChildCount);
      for (unsigned i=0; children && i<count && m_nodes<20000; ++i)
        visit(children[i],depth+1);
      return;
    }
    using GeometryFn=uintptr_t (__fastcall*)(uintptr_t,void*);
    auto fn=read<GeometryFn>(read<uintptr_t>(obj,0),VrGame::ObjectGetAsGeometrySlot);
    auto geom=fn(obj,nullptr);
    if (!geom || read<uintptr_t>(geom,VrGame::GeometrySkinInstance)) return;
    // Alpha-blended panes and cutouts cannot be treated as solid faces.
    auto alpha=read<uintptr_t>(geom,VrGame::GeometryAlphaProperty);
    if (alpha && (read<uint16_t>(alpha,VrGame::AlphaPropertyFlags)&0x201)) return;
    auto data=read<uintptr_t>(geom,VrGame::GeometryModelData);
    if (data) collect(geom,data);
  }

  void VrAoScene::collect(uintptr_t obj, uintptr_t data) {
    auto type=read<uintptr_t>(data,0);
    if (type!=VrGame::TriShapeDataVtable && type!=VrGame::TriStripsDataVtable) return;
    auto count=read<uint16_t>(data,VrGame::GeometryDataVertexCount);
    auto points=read<uintptr_t>(data,VrGame::GeometryDataVertices);
    auto triangles=read<uint16_t>(data,VrGame::GeometryTriangleCount);
    auto indices=read<uintptr_t>(data,type==VrGame::TriShapeDataVtable?VrGame::ShapeIndexData:VrGame::StripIndexData);
    if (!points || !indices || !triangles || count<3) return;
    auto t=read<std::array<float,13>>(obj,VrGame::ObjectWorldRotation);
    auto& entry=m_cache[obj];
    if (entry.seen) return;
    bool same = entry.data==data && entry.points==points && entry.indices==indices
             && entry.count==triangles && entry.transform==t;
    if (same && (!entry.refresh || m_triangles>=TriangleBudget)) {
      grid.stamp(entry.cells);
      entry.seen=true;
      return;
    }

    // Budget new or moved geometry only. Never reuse stale positions.
    if (m_triangles>=TriangleBudget) return;
    m_triangles+=triangles;
    if (!VrGameMemory::readable(points,size_t(count)*sizeof(VrVector3))) return;
    uint32_t strips=0, total=triangles*3u;
    const uint16_t* lengths=nullptr;
    if (type==VrGame::TriStripsDataVtable) {
      strips=read<uint16_t>(data,VrGame::StripCount);
      lengths=read<const uint16_t*>(data,VrGame::StripLengths);
      if (!strips || !lengths || !VrGameMemory::readable(uintptr_t(lengths),strips*2)) return;
      total=0;
      for (unsigned i=0;i<strips;++i) {
        if (lengths[i]<3) return;
        total+=lengths[i];
        if (total>triangles+2*strips) return;
      }
    } else if (read<uint32_t>(data,VrGame::ShapeIndexCount)!=total) return;
    if (!VrGameMemory::readable(indices,total*2)) return;
    auto src=reinterpret_cast<const VrVector3*>(points);
    m_positions.resize(count);
    bool clipped=false;
    for (unsigned i=0;i<count;++i) {
      auto v=src[i];
      auto row=[&](int k) { return t[9+k]+t[12]*(t[3*k]*v.x+t[3*k+1]*v.y+t[3*k+2]*v.z); };
      m_positions[i]={row(0),row(1),row(2)};
      clipped |= !grid.overlaps(m_positions[i],0);
    }
    auto idx=reinterpret_cast<const uint16_t*>(indices);
    auto& cells=entry.cells;
    cells.clear();
    auto emit=[&](unsigned i) {
      unsigned a=idx[i], b=idx[i+1], c=idx[i+2];
      if (a<count && b<count && c<count && a!=b && b!=c && a!=c && cells.size()<131072)
        grid.triangle(m_positions[a],m_positions[b],m_positions[c],cells);
    };
    if (strips) {
      unsigned base=0;
      for (unsigned i=0;i<strips;++i) {
        for (unsigned j=2;j<lengths[i];++j) emit(base+j-2);
        base+=lengths[i];
      }
    } else {
      for (unsigned i=0;i<total;i+=3) emit(i);
    }
    std::sort(cells.begin(),cells.end());
    cells.erase(std::unique(cells.begin(),cells.end()),cells.end());
    entry.refresh=false;
    entry.clipped=clipped;
    entry.transform=t;
    entry.data=data;
    entry.points=points;
    entry.indices=indices;
    entry.count=triangles;
    entry.seen=true;
    grid.stamp(cells);
  }
}
