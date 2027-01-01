#pragma once
#include "vr_ao_grid.h"
#include <array>
#include <unordered_map>

namespace dxvk {

  class VrAoScene {
  public:
    void update(VrVector3 eye, int resolution, float farEnd = 0);
    VrAoGrid grid;
    struct Stats { bool actors=false; unsigned groups=0, shapes=0, unsupported=0, missing=0, decoded=0; } stats;

  private:
    struct Mesh {
      std::array<float, 13> transform;
      uintptr_t data = 0, points = 0, indices = 0;
      uint32_t count = 0;
      bool seen = false, clipped = false, refresh = false;
      VrAoGrid::Cells cells;
    };
    void visit(uintptr_t object, unsigned depth);
    void collect(uintptr_t object, uintptr_t data);
    std::unordered_map<uintptr_t, Mesh> m_cache;
    uintptr_t m_root = 0, m_hands = 0;
    unsigned m_budget = 0;
    unsigned m_nodes = 0, m_triangles = 0;
    std::vector<VrVector3> m_positions;
  };

}
