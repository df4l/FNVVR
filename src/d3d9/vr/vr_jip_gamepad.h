#pragma once

#include <windows.h>
#include <xinput.h>

namespace dxvk {

  /**
   * \brief Hands the VR controllers to JIP LN's gamepad commands
   *
   * JIP LN replaces the game's XInputGetState import thunk with a hook. For
   * the buffer OSInputGlobals::Poll fills, the hook reads the pad itself,
   * keeps that state for its script commands (IsButtonPressed,
   * GetLeftTrigger, GetController, OnButtonDown...) and applies the buttons
   * scripts disable, hold or tap to what the game gets. Other callers get a
   * copy of that buffer. VrGamepadHook calls the thunk and reports the
   * controllers over its result, so JIP saw the real pad, and scripts
   * reading the gamepad saw nothing in VR.
   *
   * This puts the controllers below JIP instead: the XInput function its
   * hook calls is swapped for one of ours, so the game and JIP both see the
   * controllers, with JIP's changes on top. Without JIP, or with a hook
   * that does not have the expected code, nothing is changed.
   * See findings/nvse-compat.md §5.1.
   *
   * Only used on the game's main thread.
   */
  class VrJipGamepad {

  public:

    using GetStateFn = DWORD (WINAPI*)(DWORD index, XINPUT_STATE* state);

    /**
     * \brief Puts a function below JIP LN's hook once JIP holds the thunk
     *
     * Cheap while the thunk is the game's own, so it can be called on
     * every poll: JIP takes the thunk late in the game's start. Once
     * another module holds it, the result is final.
     *
     * \param [in] provider Called by JIP's hook in place of XInput, with
     *    the game's polling buffer
     * \returns \c true once JIP reads the gamepad from \c provider
     */
    static bool attach(GetStateFn provider);

    /**
     * \brief The XInput function JIP LN called before \ref attach
     *
     * Only valid once \ref attach returned \c true.
     */
    static GetStateFn original();

  };

}
