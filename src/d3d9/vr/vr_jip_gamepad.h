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
   * This puts the controllers below JIP instead: the pointer through which
   * JIP's hook calls XInput is swapped for one of our functions, so the game
   * and JIP both see the controllers, with JIP's changes on top. The
   * pointer is found without reading JIP's code, so that it does not depend
   * on JIP's version: it is the one slot of the data of the module the
   * thunk jumps into that holds XInput's export (only reachable by ordinal,
   * so the module must keep it). Another module that takes the thunk the
   * same way is handled alike. With no such module, or none or several
   * such slots, nothing is changed. See findings/nvse-compat.md §5.28.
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
     * \param [in] provider Called by the holder's hook in place of XInput
     * \returns \c true once JIP reads the gamepad from \c provider
     */
    static bool attach(GetStateFn provider);

    /**
     * \brief Gives the holder its pointer to XInput back, for good
     *
     * For a holder whose hook turns out not to read the gamepad through
     * the pointer \ref attach found.
     */
    static void detach();

    /**
     * \brief The XInput function the holder called before \ref attach
     *
     * Only valid once \ref attach returned \c true.
     */
    static GetStateFn original();

  };

}
