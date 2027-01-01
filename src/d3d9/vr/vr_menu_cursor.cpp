#include "../../util/log/log.h"

#include "vr_game_addresses.h"
#include "vr_game_memory.h"
#include "vr_menu_cursor.h"
#include "vr_controller_pad.h"

namespace dxvk {

  namespace {

    // Both are __thiscall without arguments
    using PollFn         = void (__fastcall*)(void* input, void* unused);
    using UpdateCursorFn = void (__fastcall*)(void* interfaceManager, void* unused);

    using InterfaceSizeFn = float (__cdecl*)();
    using IsMenuActiveFn  = bool (__cdecl*)(uint32_t menuId, uint32_t unused);

    constexpr uint8_t ButtonDown = 0x80;

    using MouseAxisFn = int32_t (__fastcall*)(void* input, void* unused, int32_t axis);

    bool g_installed = false;

    VrPointerState g_state;

    /// Whether the pointer pressed the right button, which only the touch
    /// of the Pip-Boy does: otherwise the button is left to the mouse
    bool g_rightButtonDown = false;

    uintptr_t g_pluginMouseWheel = 0;

    /// What the poll call reached before us, the game's function or a plugin's hook
    uintptr_t g_poll = VrGame::Poll;

    template<typename T>
    T& field(void* object, uintptr_t offset) {
      return *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(object) + offset);
    }

    /// What the hook gave the game at the last poll it wrote, and whether it wrote
    uint8_t g_lastButton = 0;
    bool    g_wrote      = false;

    void __fastcall pollHook(void* input, void* unused) {
      reinterpret_cast<PollFn>(g_poll)(input, unused);

      uint32_t left = field<int32_t>(input, VrGame::InputMouseSwapped) ? 1 : 0;

      if (!g_state.cursorActive) {
        // Without a mouse device the game leaves the mouse state alone: let
        // go of the button and the wheel once, without a release the
        // interface would take for a click
        if (g_wrote) {
          field<int32_t>(input, VrGame::InputMouseWheel) = 0;
          field<uint8_t>(input, VrGame::InputMouseButtons + left)       = 0;
          field<uint8_t>(input, VrGame::InputMouseButtonsBefore + left) = 0;

          if (g_rightButtonDown) {
            field<uint8_t>(input, VrGame::InputMouseButtons + 1 - left)       = 0;
            field<uint8_t>(input, VrGame::InputMouseButtonsBefore + 1 - left) = 0;
            g_rightButtonDown = false;
          }

          g_lastButton = 0;
          g_wrote      = false;
        }
        return;
      }

      // The laser places the cursor, the real mouse would move it away
      field<int32_t>(input, VrGame::InputMouseX)     = 0;
      field<int32_t>(input, VrGame::InputMouseY)     = 0;
      field<int32_t>(input, VrGame::InputMouseWheel) = g_state.wheel;

      // The button before is what we gave at the last poll. With a mouse
      // device Poll has just copied it there; without one (no mouse attached
      // when the game started) nothing does, and the interface, which clicks
      // on a release, would never see the button come up
      uint8_t button = g_state.button ? ButtonDown : 0;
      field<uint8_t>(input, VrGame::InputMouseButtonsBefore + left) = g_lastButton;
      field<uint8_t>(input, VrGame::InputMouseButtons + left)       = button;
      g_lastButton = button;
      g_wrote      = true;

      // The right button only while the touch of the Pip-Boy holds it, and
      // once more to let it go, with its state before as for the left one
      if (g_state.rightButton || g_rightButtonDown) {
        field<uint8_t>(input, VrGame::InputMouseButtonsBefore + 1 - left) = g_rightButtonDown ? ButtonDown : 0;
        field<uint8_t>(input, VrGame::InputMouseButtons + 1 - left)       = g_state.rightButton ? ButtonDown : 0;
      }

      g_rightButtonDown = g_state.rightButton;
    }

    void __fastcall updateCursorHook(void* interfaceManager, void* unused) {
      void* tile = field<void*>(interfaceManager, VrGame::InterfaceCursorTile);
      void* node = tile ? field<void*>(tile, VrGame::TileNode) : nullptr;

      if (g_state.cursorActive && node) {
        float width  = reinterpret_cast<InterfaceSizeFn>(VrGame::InterfaceWidth)();
        float height = reinterpret_cast<InterfaceSizeFn>(VrGame::InterfaceHeight)();

        // X right and Z up, centred; the game clamps them to the interface
        float* translate = &field<float>(node, VrGame::NodeLocalTranslate);
        translate[0] = (g_state.cursor.x - 0.5f) * width;
        translate[2] = (0.5f - g_state.cursor.y) * height;
      }

      reinterpret_cast<UpdateCursorFn>(VrGame::UpdateCursor)(interfaceManager, unused);
    }

    // Only on a call a plugin holds: its reading of the wheel does not look
    // at the input object, where the pointer's wheel is
    int32_t __fastcall mouseWheelHook(void* input, void* unused, int32_t axis) {
      uintptr_t read = g_state.cursorActive ? VrGame::MouseAxis : g_pluginMouseWheel;
      return reinterpret_cast<MouseAxisFn>(read)(input, unused, axis);
    }

    bool isMenuActive(uint32_t menuId) {
      return reinterpret_cast<IsMenuActiveFn>(VrGame::IsMenuActive)(menuId, 0);
    }

  }


  bool VrMenuCursor::install() {
    bool sizes = VrGameMemory::matches(VrGame::InterfaceWidth,
        VrGame::InterfaceSizePrologue, sizeof(VrGame::InterfaceSizePrologue))
      && VrGameMemory::matches(VrGame::InterfaceHeight,
        VrGame::InterfaceSizePrologue, sizeof(VrGame::InterfaceSizePrologue));

    g_installed = sizes
      && VrGameMemory::canChainCall(VrGame::PollCallSite, VrGame::Poll)
      && VrGameMemory::callsTo(VrGame::UpdateCursorCallSite, VrGame::UpdateCursor)
      && VrGameMemory::chainCall(VrGame::PollCallSite, VrGame::Poll,
           reinterpret_cast<const void*>(&pollHook), &g_poll)
      && VrGameMemory::redirectCall(VrGame::UpdateCursorCallSite, VrGame::UpdateCursor,
           reinterpret_cast<const void*>(&updateCursorHook));

    uintptr_t wheelTarget = 0;

    if (g_installed && VrGameMemory::callTarget(VrGame::MouseWheelCallSite, &wheelTarget)
     && wheelTarget != VrGame::MouseAxis) {
      VrGameMemory::chainCall(VrGame::MouseWheelCallSite, VrGame::MouseAxis,
        reinterpret_cast<const void*>(&mouseWheelHook), &g_pluginMouseWheel);
    }

    if (g_installed)
      Logger::info("VR: Menu cursor hooks installed, the controllers can point at the menu panel");
    else
      Logger::warn("VR: The game's cursor calls were not found, the controllers cannot point at menus");

    return g_installed;
  }


  bool VrMenuCursor::pointerAllowed() {
    return g_installed
      && !isMenuActive(VrGame::LockPickMenuId)
      && !isMenuActive(VrGame::VatsMenuId);
  }


  bool VrMenuCursor::overTarget() {
    if (!g_installed)
      return true;

    void* interfaceManager = *reinterpret_cast<void* const*>(VrGame::InterfaceManager);
    return interfaceManager && field<void*>(interfaceManager, VrGame::InterfaceOverTile);
  }


  bool VrMenuCursor::companionWheelShown() {
    return g_installed && isMenuActive(VrGame::CompanionWheelMenuId);
  }


  uint32_t VrMenuCursor::menuToken() {
    if (!g_installed) return 0;
    auto manager=*reinterpret_cast<void* const*>(VrGame::InterfaceManager);
    if (!manager) return 0;
    uint32_t token=0;
    for (unsigned i=0;i<10;++i) {
      auto id=field<uint32_t>(manager,VrGame::InterfaceMenuStack+i*sizeof(uint32_t));
      if (!id) break;
      token=token*31u+id;
    }
    return token;
  }

  void* VrMenuCursor::containerOnTop() {
    using TopFn = bool (__cdecl*)(uint32_t);
    static const bool known = VrGameMemory::matches(VrGame::IsTopMenu,
      VrGame::IsTopMenuPrologue, sizeof(VrGame::IsTopMenuPrologue))
      && VrGameMemory::readable(VrGame::ContainerInstance, sizeof(void*));
    if (!known || !reinterpret_cast<TopFn>(VrGame::IsTopMenu)(VrGame::ContainerMenuId))
      return nullptr;
    auto menu = *reinterpret_cast<void* const*>(VrGame::ContainerInstance);
    if (!menu || !VrGameMemory::readable(uintptr_t(menu), VrGame::ContainerActiveList + sizeof(void*)))
      return nullptr;
    // Validate the native handler by its top-menu check. Some UI mods
    // wrap the menu vtable while retaining the original game handler.
    static const bool handler = [] {
      if (!VrGameMemory::readable(VrGame::ContainerGamepad, 64)) return false;
      for (uintptr_t offset=0; offset+5<=64; ++offset) {
        uintptr_t target = 0;
        if (VrGameMemory::callTarget(VrGame::ContainerGamepad+offset, &target)
            && target == VrGame::IsTopMenu) return true;
      }
      return false;
    }();
    return handler ? menu : nullptr;
  }

  bool VrMenuCursor::focusContainer(void* menu, int focus, int tab) {
    using Action = bool (__thiscall*)(void*, int, float);
    auto dispatch = reinterpret_cast<Action>(VrGame::ContainerGamepad);
    auto list = uintptr_t(menu) + (focus == 13 ? VrGame::ContainerPlayerList : VrGame::ContainerOtherList);
    return vrFocusContainer(field<uintptr_t>(menu, VrGame::ContainerActiveList), list, focus, tab,
      [&](int command) { dispatch(menu, command, 1.0f); });
  }

  void* VrMenuCursor::barterOnTop() {
    using TopFn = bool (__cdecl*)(uint32_t);
    static const bool known = VrGameMemory::matches(VrGame::IsTopMenu,
      VrGame::IsTopMenuPrologue, sizeof(VrGame::IsTopMenuPrologue))
      && VrGameMemory::readable(VrGame::BarterInstance, sizeof(void*));
    if (!known || !reinterpret_cast<TopFn>(VrGame::IsTopMenu)(VrGame::BarterMenuId))
      return nullptr;
    auto menu = *reinterpret_cast<void* const*>(VrGame::BarterInstance);
    if (!menu || !VrGameMemory::readable(uintptr_t(menu), VrGame::BarterActiveList + sizeof(void*)))
      return nullptr;
    // Validate the native handler by its top-menu check. Some UI mods
    // wrap the menu vtable while retaining the original game handler.
    static const bool handler = [] {
      if (!VrGameMemory::readable(VrGame::BarterGamepad, 64)) return false;
      for (uintptr_t offset=0; offset+5<=64; ++offset) {
        uintptr_t target = 0;
        if (VrGameMemory::callTarget(VrGame::BarterGamepad+offset, &target)
            && target == VrGame::IsTopMenu) return true;
      }
      return false;
    }();
    return handler ? menu : nullptr;
  }

  bool VrMenuCursor::focusBarter(void* menu, int focus, int tab) {
    using Action = bool (__thiscall*)(void*, int, int);
    auto dispatch = reinterpret_cast<Action>(VrGame::BarterGamepad);
    auto list = uintptr_t(menu) + (focus == 13 ? VrGame::BarterSellList : VrGame::BarterBuyList);
    if (field<uintptr_t>(menu, VrGame::BarterActiveList) != list)
      dispatch(menu, focus, 1);
    // An empty side can refuse focus. Never scroll the opposite list.
    if (field<uintptr_t>(menu, VrGame::BarterActiveList) != list) return false;
    if (tab) dispatch(menu, tab, 1);
    return true;
  }

  bool VrMenuCursor::dialogueOnTop() {
    using TopFn = bool (__cdecl*)(uint32_t);
    static const bool found = VrGameMemory::matches(VrGame::IsTopMenu,
      VrGame::IsTopMenuPrologue, sizeof(VrGame::IsTopMenuPrologue));
    return g_installed && found && reinterpret_cast<TopFn>(VrGame::IsTopMenu)(VrGame::DialogMenuId);
  }


  const VrPointerState& VrMenuCursor::current() {
    return g_state;
  }


  void VrMenuCursor::update(const VrPointerState& state) {
    g_state = state;
  }

}
