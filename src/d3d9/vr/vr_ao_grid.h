#pragma once

#include <vector>
#include <cstdint>
#include "vr_types.h"

namespace dxvk {

  struct VrAoRange {
    float start = 0, end = 0;
    static constexpr float Strength = 3.f;
    static VrAoRange fromShadows(float start, float range);
  };

  struct VrAoRefresh {
    unsigned frame = 0;
    uintptr_t root = 0, cell = 0;
    VrVector3 centre = {};
    bool due(unsigned now, uintptr_t scene, uintptr_t location, VrVector3 p, bool actors) const {
      float x=p.x-centre.x, y=p.y-centre.y, z=p.z-centre.z;
      return !frame || root!=scene || cell!=location || now-frame >= (actors ? 2u : 3u)
          || x*x+y*y+z*z >= 16.f*16.f;
    }
  };

  // One world-aligned field shared by all views. Integer origins keep cell
  // boundaries fixed when the camera moves. Cell centres are at i + 0.5.
  class VrAoGrid {
  public:
    using Cells = std::vector<uint32_t>;
    bool begin(VrVector3 eye, int resolution, float farEnd = 0, bool clear = true);
    // Keep the entire blend inside the fine field despite snapping (4),
    // movement before the next refresh (up to 16 world units), and taps (6).
    float blendEnd() const { return (side*.5f - 11.f)*pitch - 16.f; }
    void triangle(VrVector3 a, VrVector3 b, VrVector3 c, Cells& cells) const;
    void limb(VrVector3 start, VrVector3 end, float radius);
    void sphere(VrVector3 centre, float radius);
    // Remap overlapping cells without moving their world-space positions.
    void rebase(Cells& cells, VrVector3 oldOrigin) const;
    void stamp(const Cells& cells);
    bool overlaps(VrVector3 centre, float radius) const;
    VrVector3 local(VrVector3 p) const;
    size_t occupied = 0;
    int side = 0;
    float pitch = 0;
    VrVector3 origin;
    std::vector<uint8_t> density;

  private:
    uint32_t index(int x, int y, int z) const { return x + side*(y + side*z); }
  };

}
