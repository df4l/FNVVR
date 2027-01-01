#pragma once
#include "vr_ao_worker.h"
#include <array>
#include <unordered_map>
#include <unordered_set>

namespace dxvk {

  class VrAoScene {
  public:
    void update(VrVector3 eye, int resolution, float farEnd = 0);
    VrAoGrid grid;
    bool pending=false, changed=false;
    size_t filled=0;
    bool poll() {
      if (!pending) return false;
      if (m_reuse) {
        pending=m_reuse=changed=false;
        return true;
      }
      if (!m_worker.take()) return false;
      pending=false;
      changed=m_worker.job.changed;
      filled=m_worker.job.filled;
      std::swap(grid,m_worker.job.grid);
      return true;
    }
    struct Stats { bool actors=false; unsigned groups=0, shapes=0, unsupported=0, missing=0, decoded=0; } stats;

  private:
    struct Mesh : VrAoShape {
      std::array<float, 13> transform;
      uintptr_t data = 0, points = 0, indices = 0;
      uint32_t count = 0, vertices = 0;
      uintptr_t group = 0;
      bool seen = false;
    };
    void visit(uintptr_t object, unsigned depth);
    void collect(uintptr_t object, uintptr_t data);
    std::unordered_map<uintptr_t, Mesh> m_cache;
    uintptr_t m_root = 0, m_hands = 0;
    std::unordered_set<uintptr_t> m_reusedGroups;
    uintptr_t m_staticGroup=0, m_cell=0;
    unsigned m_scan=0, m_budget=0;
    bool m_incomplete=false, m_reuse=false;
    unsigned m_nodes = 0, m_triangles = 0;
    std::vector<VrVector3> m_positions;
    // Destroy the worker before its cache and published grid.
    VrAoWorker m_worker;
  };

}
