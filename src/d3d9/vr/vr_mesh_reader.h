#pragma once
#include "vr_game_nodes.h"
#include "vr_game_memory.h"
#include <array>

namespace dxvk {
  template<class T> T vrMeshRead(uintptr_t object, uintptr_t offset) {
    return *reinterpret_cast<const T*>(object+offset);
  }

  // Decode the same validated NiTriShape/NiTriStrips data for AO and sunlight.
  template<class Vertex, class Triangle>
  bool vrReadTriangles(uintptr_t data, uintptr_t type, uint16_t count, uintptr_t points,
      uint16_t triangles, uintptr_t indices, const std::array<float,13>& t,
      std::vector<VrVector3>& m_positions, Vertex vertex, Triangle triangle) {
    if (!VrGameMemory::readable(points,size_t(count)*sizeof(VrVector3))) return false;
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
    } else if (vrMeshRead<uint32_t>(data,VrGame::ShapeIndexCount)!=total) return false;
    if (!VrGameMemory::readable(indices,total*2)) return false;
    auto src=reinterpret_cast<const VrVector3*>(points);
    m_positions.resize(count);

    for (unsigned i=0;i<count;++i) {
      auto v=src[i];
      auto row=[&](int k) { return t[9+k]+t[12]*(t[3*k]*v.x+t[3*k+1]*v.y+t[3*k+2]*v.z); };
      m_positions[i]={row(0),row(1),row(2)};
      vertex(m_positions[i]);
    }
    auto idx=reinterpret_cast<const uint16_t*>(indices);
    auto emit=[&](unsigned i) {
      unsigned a=idx[i], b=idx[i+1], c=idx[i+2];
      if (a<count && b<count && c<count && a!=b && b!=c && a!=c)
        triangle(a,b,c);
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
    return true;
  }
}
