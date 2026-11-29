#include <cstring>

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
      /// JIP's hook calls our provider
      Attached,
      /// Another module holds the thunk, or JIP's code is not the expected one
      Unknown,
    };

    State g_state = State::Waiting;

    VrJipGamepad::GetStateFn g_original = nullptr;

    // The XInput export JIP's hook calls: XInputGetStateEx, which also
    // reports the guide button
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

    /// Address of the function pointer JIP's hook calls XInput through, or 0
    ///
    /// The hook starts by telling the polling buffer from the other callers'
    /// (JIP-LN-NVSE internal/xinput.cpp, Hook_XInputGetState):
    ///   mov eax,[esp+8] / mov ecx,XInputPollState / cmp eax,ecx / jz poll
    /// and the polling branch calls through the pointer at once:
    ///   poll: push ecx / push 0 / call [XInputGetStateEx]
    uintptr_t findXInputPointer(uintptr_t hook) {
      uint8_t start[] = { 0x8B, 0x44, 0x24, 0x08, 0xB9, 0, 0, 0, 0, 0x3B, 0xC1 };
      uint32_t buffer = uint32_t(VrGame::XInputPollState);
      std::memcpy(&start[5], &buffer, sizeof(buffer));

      if (!VrGameMemory::matches(hook, start, sizeof(start))
       || !VrGameMemory::readable(hook + sizeof(start), 6))
        return 0;

      uintptr_t branch = hook + sizeof(start);
      uintptr_t poll   = 0;

      if (readField<uint8_t>(branch) == 0x74)
        poll = branch + 2 + readField<int8_t>(branch + 1);
      else if (readField<uint8_t>(branch) == 0x0F && readField<uint8_t>(branch + 1) == 0x84)
        poll = branch + 6 + readField<int32_t>(branch + 2);
      else
        return 0;

      const uint8_t call[] = { 0x51, 0x6A, 0x00, 0xFF, 0x15 };

      if (!VrGameMemory::matches(poll, call, sizeof(call))
       || !VrGameMemory::readable(poll + sizeof(call), 4))
        return 0;

      uintptr_t pointer = readField<uint32_t>(poll + sizeof(call));
      return VrGameMemory::readable(pointer, sizeof(uintptr_t)) ? pointer : 0;
    }

    uintptr_t xinputGetStateEx() {
      HMODULE xinput = GetModuleHandleW(L"xinput1_3.dll");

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

    uintptr_t hook    = thunkTarget();
    uintptr_t pointer = hook ? findXInputPointer(hook) : 0;
    uintptr_t xinput  = xinputGetStateEx();

    // JIP's hook reaches XInput itself: the pointer must hold the export,
    // otherwise another module stands between them
    if (!pointer || !xinput || readField<uintptr_t>(pointer) != xinput) {
      Logger::info(str::format("VR: Another module holds the game's XInputGetState thunk (jump to 0x",
        std::hex, hook, "), mods that read the gamepad through it see the real gamepad, not the VR controllers"));
      g_state = State::Unknown;
      return false;
    }

    g_original = reinterpret_cast<GetStateFn>(xinput);
    InterlockedExchange(reinterpret_cast<volatile LONG*>(pointer), LONG(reinterpret_cast<uintptr_t>(provider)));

    Logger::info(str::format("VR: JIP LN's gamepad hook at 0x", std::hex, hook,
      " reads the VR controllers, mods using its gamepad commands see them"));
    g_state = State::Attached;
    return true;
  }


  VrJipGamepad::GetStateFn VrJipGamepad::original() {
    return g_original;
  }

}
