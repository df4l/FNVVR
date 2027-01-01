#pragma once
#include "vr_game_nodes.h"
#include "vr_shadow_material.h"
#include "vr_game_memory.h"
#include <array>
#include <cstring>

namespace dxvk {
  template<class T> T vrMeshRead(uintptr_t object, uintptr_t offset) {
    return *reinterpret_cast<const T*>(object+offset);
  }

  // Both geometry collectors operate on live NiGeometry objects. Read
  // material state before consulting any cached triangles or voxel stamps.
  inline bool vrMeshCasts(uintptr_t geom) {
    auto alpha=vrMeshRead<uintptr_t>(geom,VrGame::GeometryAlphaProperty);
    auto shader=vrMeshRead<uintptr_t>(geom,VrGame::GeometryShaderProperty);
    return vrOpaqueCaster(shader ? vrMeshRead<uint32_t>(shader,VrGame::BsShaderType) : 0,
                          alpha ? vrMeshRead<uint16_t>(alpha,VrGame::AlphaPropertyFlags) : 0);
  }

  // Follow the same RTTI chains as the visibility pass. Some derived nodes
  // have specialized GetAs... slots, and mods may replace a data vtable.
  inline bool vrMeshKind(uintptr_t object,uintptr_t base) {
    using GetType=uintptr_t (__fastcall*)(uintptr_t,void*);
    auto fn=vrMeshRead<GetType>(vrMeshRead<uintptr_t>(object,0),VrGame::ObjectGetRttiSlot);
    auto type=fn(object,nullptr);
    for (unsigned i=0; type && i<16; ++i) {
      if (type==base) return true;
      type=vrMeshRead<uintptr_t>(type,VrGame::RttiBase);
    }
    return false;
  }

  inline uintptr_t vrMeshType(uintptr_t data) {
    auto type=vrMeshRead<uintptr_t>(data,0);
    if (type==VrGame::TriShapeDataVtable || type==VrGame::ShapeDynamicData) return VrGame::TriShapeDataVtable;
    if (type==VrGame::TriStripsDataVtable || type==VrGame::StripsDynamicData) return VrGame::TriStripsDataVtable;
    using GetType=uintptr_t (__fastcall*)(uintptr_t,void*);
    auto fn=vrMeshRead<GetType>(type,VrGame::ObjectGetRttiSlot);
    auto r=fn(data,nullptr);
    for (unsigned i=0; r && i<8; ++i) {
      auto name=vrMeshRead<const char*>(r,VrGame::RttiName);
      if (name && !std::strcmp(name,"NiTriShapeData")) return VrGame::TriShapeDataVtable;
      if (name && !std::strcmp(name,"NiTriStripsData")) return VrGame::TriStripsDataVtable;
      r=vrMeshRead<uintptr_t>(r,VrGame::RttiBase);
    }
    return 0;
  }

  inline uintptr_t vrMeshIndices(uintptr_t data,uintptr_t type,unsigned triangles) {
    if (type==VrGame::TriStripsDataVtable) return vrMeshRead<uintptr_t>(data,VrGame::StripIndexData);
    auto indices=vrMeshRead<uintptr_t>(data,VrGame::ShapeIndexData);
    if (indices && vrMeshRead<uint32_t>(data,VrGame::ShapeIndexCount)==3u*triangles) return indices;
    auto buffer=vrMeshRead<uintptr_t>(data,VrGame::GeometryBuffer);
    if (!buffer || !VrGameMemory::readable(buffer,VrGame::BufferTriangles+sizeof(uintptr_t)) ||
        vrMeshRead<uint32_t>(buffer,VrGame::BufferTrianglePoints)!=3u*triangles) return 0;
    return vrMeshRead<uintptr_t>(buffer,VrGame::BufferTriangles);
  }

  // Start at the loaded cells, not the shadow manager. Traverse actual
  // model groups even when their parent is culled from the camera view.
  template<class Visit>
  unsigned vrVisitCells(bool actors,Visit visit,bool staticOnly=false) {
    auto tes=vrMeshRead<uintptr_t>(VrGame::TesSingleton,0);
    if (!tes) return 0;
    auto interior=vrMeshRead<uintptr_t>(tes,VrGame::TesInteriorCell);
    auto player=vrMeshRead<uintptr_t>(VrGame::Player,0);
    auto current=interior ? interior : player ? vrMeshRead<uintptr_t>(player,VrGame::RefParentCellOffset) : 0;
    unsigned groups=0;
    auto cell=[&](uintptr_t c) {
      if (!c || !VrGameMemory::readable(c,VrGame::CellRenderDataOffset+sizeof(uintptr_t))) return;
      auto data=vrMeshRead<uintptr_t>(c,VrGame::CellRenderDataOffset);
      if (!data || !VrGameMemory::readable(data,sizeof(uintptr_t))) return;
      auto master=vrMeshRead<uintptr_t>(data,0);
      if (!master || !VrGameMemory::readable(master,VrGame::NodeChildCount+2)) return;
      auto children=vrMeshRead<const uintptr_t*>(master,VrGame::NodeChildren);
      unsigned count=vrMeshRead<uint16_t>(master,VrGame::NodeChildCount);
      if (!children || count<5 || !VrGameMemory::readable(uintptr_t(children),5*sizeof(uintptr_t))) return;
      // Static objects, dynamic objects, terrain, and optionally actors.
      for (unsigned i:{3u,4u,2u,0u}) {
        if ((staticOnly && (i==4 || i==0)) || (!i && !actors) || !children[i]) continue;
        ++groups;
        visit(children[i],i==3 || i==2);
      }
    };
    cell(current);
    auto grid=vrMeshRead<uintptr_t>(tes,VrGame::TesCellGrid);
    if (!interior && grid) {
      unsigned side=vrMeshRead<uint32_t>(grid,VrGame::CellGridSide);
      auto cells=vrMeshRead<const uintptr_t*>(grid,VrGame::CellGridEntries);
      if (side && side<=25 && cells && VrGameMemory::readable(uintptr_t(cells),side*side*sizeof(uintptr_t))) {
        for (unsigned i=0;i<side*side;++i) if (cells[i]!=current) cell(cells[i]);
      }
    }
    if (!groups && !staticOnly) visit(vrMeshRead<uintptr_t>(tes,VrGame::TesObjectRoot),false);
    return groups;
  }

  bool vrPackedVertices(uintptr_t data,unsigned count,std::vector<VrVector3>& positions);
  bool vrPackedIndices(uintptr_t data,unsigned count,std::vector<uint16_t>& indices);

  // Decode the same validated NiTriShape/NiTriStrips data for AO and sunlight.
  template<class Vertex, class Triangle>
  bool vrReadTriangles(uintptr_t data, uintptr_t type, uint16_t count, uintptr_t points,
      uint16_t triangles, uintptr_t indices, const std::array<float,13>& t,
      std::vector<VrVector3>& m_positions, Vertex vertex, Triangle triangle) {
    if (points && !VrGameMemory::readable(points,size_t(count)*sizeof(VrVector3))) return false;
    uint32_t strips=0, total=triangles*3u;
    const uint16_t* lengths=nullptr;
    if (type==VrGame::TriStripsDataVtable) {
      strips=vrMeshRead<uint16_t>(data,VrGame::StripCount);
      lengths=vrMeshRead<const uint16_t*>(data,VrGame::StripLengths);
      if (!strips || !lengths || !VrGameMemory::readable(uintptr_t(lengths),strips*2)) return false;
      total=0;
      for (unsigned i=0;i<strips;++i) {
        if (lengths[i]<3) return false;
        total+=lengths[i];
        if (total>triangles+2*strips) return false;
      }
    }
    std::vector<uint16_t> packed;
    if (!indices) {
      if (!vrPackedIndices(data,total,packed)) return false;
      indices=uintptr_t(packed.data());
    } else if (!VrGameMemory::readable(indices,total*2)) return false;
    if (!points && !vrPackedVertices(data,count,m_positions)) return false;
    auto src=points ? reinterpret_cast<const VrVector3*>(points) : m_positions.data();
    m_positions.resize(count);

    for (unsigned i=0;i<count;++i) {
      auto v=src[i];
      auto row=[&](int k) { return t[9+k]+t[12]*(t[3*k]*v.x+t[3*k+1]*v.y+t[3*k+2]*v.z); };
      m_positions[i]={row(0),row(1),row(2)};
      vertex(m_positions[i]);
    }
    auto idx=reinterpret_cast<const uint16_t*>(indices);
    bool emitted=false;
    auto emit=[&](unsigned i) {
      unsigned a=idx[i], b=idx[i+1], c=idx[i+2];
      if (a<count && b<count && c<count && a!=b && b!=c && a!=c) {
        triangle(a,b,c);
        emitted=true;
      }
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
    return emitted;
  }
}
