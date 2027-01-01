#pragma once
#include <cstdint>

namespace dxvk {
  // A leaf card has no usable coverage without its texture. A solid
  // SpeedTree branch (0x0a) can still cast when no alpha test is active.
  constexpr bool vrOpaqueCaster(uint32_t shaderType, uint16_t alphaFlags) {
    if (alphaFlags & 0x201) return false;
    switch (shaderType) {
      case 4:    // TallGrass
      case 6:    // SpeedTreeLeaf
      case 0x0b: // SpeedTreeBillboard
      case 0x18: // DistantTree
        return false;
      default:
        return true;
    }
  }
}
