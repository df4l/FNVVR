#pragma once
#include "../d3d9_include.h"
#include "../../util/com/com_pointer.h"
#include "vr_sun_math.h"
#include <vector>
#include <unordered_map>
#include <unordered_set>

namespace dxvk {
  class VrSun {
    struct Cascade {
      Com<IDirect3DTexture9> texture;
      Com<IDirect3DSurface9> depth;
      VrSunMap map;
      unsigned stamp = 0, retry = 0;
      float weight = 0;
    };
    struct CachedMesh {
      uintptr_t data=0, points=0, indices=0;
      uint16_t count=0, triangles=0;
      std::array<float,13> transform={};
      unsigned stamp=0;
      std::vector<VrVector3> vertices;
    };
    std::unordered_map<uintptr_t,CachedMesh> m_cache;
    size_t m_cachedVertices=0;
    struct Candidate { uintptr_t object; float radius; };
    Cascade m_maps[3];
    VrSunDirection m_direction;
    unsigned m_source[3]={0,1,2};
    unsigned m_rebuilds=0, m_rendered=0;
    double m_rebuildMs=0;
    Com<IDirect3DSurface9> m_dummy;
    std::vector<Candidate> m_candidates;
    std::vector<VrVector3> m_points, m_vertices;
    uintptr_t m_root=0, m_world=0, m_hands=0, m_sky=0, m_weather=0;
    unsigned m_nodes=0, m_frame=0, m_next=0;
    bool m_failed=false;
    float m_strength=0;
    void visit(uintptr_t object, const VrSunMap& map, unsigned level);
    bool gather(const VrSunMap& map);
    VrSunBudget m_budget;
    VrSunMap m_buildMap;
    std::unordered_set<uintptr_t> m_seen;
    unsigned m_build=3, m_remaining=0, m_slices=0;
    double m_peakMs=0;
    bool render(IDirect3DDevice9* device, Cascade& cascade, UINT size);
  public:
    // Called within the opaque pass state block. Only the first eye updates maps.
    void update(IDirect3DDevice9* device, unsigned frame, VrVector3 centre, float range, UINT size, double aoMs);
    bool active() const { return m_strength>0; }
    bool bind(IDirect3DDevice9* device, VrVector3 eye, UINT size, float opacity);
  };
}
