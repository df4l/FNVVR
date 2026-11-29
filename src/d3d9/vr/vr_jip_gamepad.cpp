#include <cstring>
#include <string>

#include "../../util/log/log.h"
#include "../../util/util_string.h"

#include "vr_game_addresses.h"
#include "vr_game_memory.h"
#include "vr_jip_gamepad.h"

namespace dxvk {

  namespace {

    enum class State {
      /// The thunk is still the game's own
      Waiting,
      /// The holder's pointer to XInput calls our provider
      Attached,
      /// The holder has no single pointer to XInput, it is left alone
      Unknown,
    };

    State g_state = State::Waiting;

    VrJipGamepad::GetStateFn g_original = nullptr;

    uintptr_t g_slot = 0;

    // The XInput export JIP's hook calls, XInputGetStateEx, which also
    // reports the guide button; it has no name
    constexpr WORD XInputGetStateExOrdinal = 100;

    template<typename T>
    T readField(uintptr_t address) {
      T value;
      std::memcpy(&value, reinterpret_cast<const void*>(address), sizeof(value));
      return value;
    }

    /// Where the thunk jumps to, or 0 if it is not a relative jump
    uintptr_t thunkTarget() {
      const uint8_t jump[] = { 0xE9 };

      if (!VrGameMemory::matches(VrGame::XInputGetStateThunk, jump, sizeof(jump))
       || !VrGameMemory::readable(VrGame::XInputGetStateThunk, 5))
        return 0;

      return VrGame::XInputGetStateThunk + 5 + readField<int32_t>(VrGame::XInputGetStateThunk + 1);
    }

    /// The module the thunk jumps into, or null if it is the game, this
    /// library or XInput itself
    HMODULE holderModule(uintptr_t hook, HMODULE xinput) {
      HMODULE module = nullptr;

      if (!VrGameMemory::isOtherModule(hook)
       || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(hook), &module)
       || module == xinput)
        return nullptr;

      return module;
    }

    /// The one slot of the module's data that holds \c xinput, or 0 if
    /// there is none or more than one
    ///
    /// The export is only reachable by ordinal, so the module keeps it in
    /// a pointer of its own (JIP: GetProcAddress into a global, called by
    /// its hook). Only the module's data is read, never its code, so this
    /// does not depend on how the module's version writes its hook.
    uintptr_t findXInputSlot(HMODULE module, uintptr_t xinput) {
      auto base = reinterpret_cast<uintptr_t>(module);
      auto dos  = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
      auto nt   = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);

      if (dos->e_magic != IMAGE_DOS_SIGNATURE || nt->Signature != IMAGE_NT_SIGNATURE)
        return 0;

      const IMAGE_SECTION_HEADER* section = IMAGE_FIRST_SECTION(nt);
      constexpr DWORD DataSections = IMAGE_SCN_CNT_INITIALIZED_DATA | IMAGE_SCN_CNT_UNINITIALIZED_DATA;

      uintptr_t found = 0;
      uint32_t  count = 0;

      for (uint32_t i = 0; i < nt->FileHeader.NumberOfSections; i++, section++) {
        if (!(section->Characteristics & DataSections) || (section->Characteristics & IMAGE_SCN_MEM_EXECUTE))
          continue;

        uintptr_t start = base + section->VirtualAddress;
        size_t    size  = section->Misc.VirtualSize & ~size_t(sizeof(uint32_t) - 1);

        if (!size || !VrGameMemory::readable(start, size))
          continue;

        for (uintptr_t slot = start; slot < start + size; slot += sizeof(uint32_t)) {
          if (*reinterpret_cast<const uint32_t*>(slot) == uint32_t(xinput)) {
            found = slot;
            count++;
          }
        }
      }

      return count == 1 ? found : 0;
    }

    /// Puts \c provider in the slot, whatever the section's protection
    bool writeSlot(uintptr_t slot, uintptr_t provider) {
      DWORD oldProtect = 0;

      if (!VirtualProtect(reinterpret_cast<void*>(slot), sizeof(uint32_t), PAGE_READWRITE, &oldProtect))
        return false;

      InterlockedExchange(reinterpret_cast<volatile LONG*>(slot), LONG(provider));
      VirtualProtect(reinterpret_cast<void*>(slot), sizeof(uint32_t), oldProtect, &oldProtect);
      return true;
    }

    std::string moduleName(HMODULE module) {
      char path[MAX_PATH] = { };

      if (!module || !GetModuleFileNameA(module, path, MAX_PATH))
        return "an unknown module";

      const char* name = std::strrchr(path, '\\');
      return name ? name + 1 : path;
    }

    uintptr_t xinputGetStateEx(HMODULE xinput) {
      return xinput
        ? reinterpret_cast<uintptr_t>(GetProcAddress(xinput, MAKEINTRESOURCEA(XInputGetStateExOrdinal)))
        : 0;
    }

  }


  bool VrJipGamepad::attach(GetStateFn provider) {
    if (g_state != State::Waiting)
      return g_state == State::Attached;

    if (VrGameMemory::matches(VrGame::XInputGetStateThunk,
        VrGame::XInputGetStateThunkBytes, sizeof(VrGame::XInputGetStateThunkBytes)))
      return false;

    HMODULE   xinputModule = GetModuleHandleW(L"xinput1_3.dll");
    uintptr_t xinput = xinputGetStateEx(xinputModule);
    uintptr_t hook   = thunkTarget();
    HMODULE   holder = hook ? holderModule(hook, xinputModule) : nullptr;
    uintptr_t slot   = holder && xinput ? findXInputSlot(holder, xinput) : 0;

    if (!slot || !writeSlot(slot, reinterpret_cast<uintptr_t>(provider))) {
      Logger::info(str::format("VR: ", moduleName(holder), " holds the game's XInputGetState thunk (jump to 0x",
        std::hex, hook, ") without one pointer to XInput, mods that read the gamepad through it see the real gamepad, not the VR controllers"));
      g_state = State::Unknown;
      return false;
    }

    g_original = reinterpret_cast<GetStateFn>(xinput);
    g_slot     = slot;

    Logger::info(str::format("VR: ", moduleName(holder), " holds the game's XInputGetState thunk, its pointer to XInput at 0x",
      std::hex, slot, " now reads the VR controllers, mods using its gamepad commands see them"));
    g_state = State::Attached;
    return true;
  }


  void VrJipGamepad::detach() {
    if (g_state != State::Attached)
      return;

    writeSlot(g_slot, reinterpret_cast<uintptr_t>(g_original));
    g_state = State::Unknown;
  }


  VrJipGamepad::GetStateFn VrJipGamepad::original() {
    return g_original;
  }

}
