#include <cstdint>

#include "vr_performance_mode.h"
#include "vr_game_addresses.h"
#include "vr_game_memory.h"

#include "../../util/log/log.h"

namespace dxvk {

  namespace {

    // The byte RenderBlendedDecals tests, or nullptr before the world exists
    uint8_t* renderDecalsFlag() {
      auto main = *reinterpret_cast<uint8_t* const*>(VrGame::MainSingleton);

      if (!main)
        return nullptr;

      auto accumulator = *reinterpret_cast<uint8_t* const*>(main + VrGame::MainWorldAccumulator);
      return accumulator ? accumulator + VrGame::AccumulatorRenderDecals : nullptr;
    }

  }


  bool VrPerformanceMode::install() {
    m_supported = VrGameMemory::matches(VrGame::RenderBlendedDecals,
        VrGame::RenderBlendedDecalsPrologue, sizeof(VrGame::RenderBlendedDecalsPrologue))
      && VrGameMemory::readable(VrGame::MainSingleton, sizeof(uintptr_t));

    if (!m_supported)
      Logger::warn("VR: The performance mode does nothing, the executable is not the supported version");

    return m_supported;
  }


  void VrPerformanceMode::update() {
    if (!m_supported || (!m_enabled && !m_hidden))
      return;

    uint8_t* flag = renderDecalsFlag();

    if (!flag)
      return;

    *flag = m_enabled ? 0 : 1;

    if (m_enabled != m_hidden) {
      Logger::info(m_enabled
        ? "VR: The performance mode hides the world's decals"
        : "VR: The world's decals are shown again");
    }

    m_hidden = m_enabled;
  }

}
