#include <algorithm>
#include <cmath>

#include "../../util/log/log.h"

#include "vr_controller_pad.h"
#include "vr_controls.h"
#include "vr_game_addresses.h"
#include "vr_gamepad_hook.h"
#include "vr_menu_cursor.h"

namespace dxvk {

  namespace {

    const uint8_t* gameBindings() {
      auto input = *reinterpret_cast<const uint8_t* const*>(VrGame::InputGlobals);
      return input ? input + VrGame::InputControllerBindings : nullptr;
    }

    // Deflection of the navigation stick that counts as gamepad navigation
    constexpr float NavigateThreshold = 0.5f;

    // Length of the right controller's tap when the finger touches the
    // Pip-Boy's screen, in nanoseconds
    constexpr int64_t TouchHapticTime = 15'000'000;

    constexpr VrAction MenuButtons[] = {
      VrAction::MenuSelect,
      VrAction::MenuBack,
      VrAction::MenuAlternate,
      VrAction::MenuOption,
      VrAction::MenuPrevious,
      VrAction::MenuNext,
    };

  }


  VrControls::VrControls(IVRBackend& backend)
  : m_backend(backend) { }


  void VrControls::setHeadLook(std::unique_ptr<VrHeadLook> headLook) {
    m_headLook = std::move(headLook);
  }


  void VrControls::setTurnConfig(const VrTurnConfig& turn) {
    if (m_headLook)
      m_headLook->setTurnConfig(turn);
  }


  void VrControls::setSneak(std::unique_ptr<VrSneak> sneak) {
    m_sneak = std::move(sneak);
  }


  void VrControls::setSneakConfig(const VrSneakConfig& config) {
    if (m_sneak)
      m_sneak->setConfig(config);
  }


  void VrControls::recenter() {
    if (m_headLook)
      m_headLook->recenter();

    if (m_sneak)
      m_sneak->recenter();
  }


  void VrControls::update(
    const VrInputState&         input,
          VrGameStateKind       state,
    const VrPose*               reference,
    const VrPanelPlacement*     menuPanel,
          float                 dt) {
    // The actions were read in the context chosen on the previous frame
    VrActionState actions = m_filter.update(input.actions, m_context, dt);

    if (m_sneak) {
      bool inGame = state == VrGameStateKind::InGame && m_context == VrInputContext::Game;
      m_sneak->update(input.isHeadTracked ? &input.headPose.position.y : nullptr, inGame, dt);
    }

    if (m_terminalPanel && m_context == VrInputContext::Menu && input.hasActions)
      updateTerminal(input, actions, dt);
    else
      updateGameInput(input, actions, state, menuPanel, dt);

    if (m_headLook) {
      VrPose head;
      bool tracked = input.isHeadTracked && reference;

      if (tracked)
        head = vrComputeEyeInReference(*reference, input.headPose);

      // The first actions read in another context can show a centred stick
      // while it is still held: the stick does not turn then, and a stick
      // held over the change waits until it was released
      bool dialogue = m_dialogueShown && m_context == VrInputContext::Menu;
      bool turns = !m_rightStickTaken && m_context == m_previousContext
        && (m_context == VrInputContext::Game || dialogue);

      float turn = dialogue ? dialogueTurn(input.actions.turn) : input.actions.turn.x;
      m_headLook->update(tracked ? &head : nullptr, turns ? &turn : nullptr, dt);

      if (dialogue && state == VrGameStateKind::Menu)
        m_headLook->applyPendingTurn();
    }

    m_previousContext = m_context;

    m_context = state == VrGameStateKind::InGame
      ? VrInputContext::Game
      : VrInputContext::Menu;

    m_backend.setInputContext(m_context);
  }


  void VrControls::updateGameInput(
    const VrInputState&         input,
          VrActionState&        actions,
          VrGameStateKind       state,
    const VrPanelPlacement*     menuPanel,
          float                 dt) {
    m_terminalPointer  = VrPointerState();
    m_terminalBack     = false;
    m_terminalBackDown = actions.isPressed(VrAction::MenuBack);

    // Pressed and released on alternate frames: a button held down does not
    // close the Pip-Boy until it is released
    m_menuBackDown = m_menuBack && !m_menuBackDown && m_context == VrInputContext::Menu;

    if (m_menuBackDown)
      actions.setPressed(VrAction::MenuBack, true);

    if ((m_swingsWithHand || m_handsFree) && m_context == VrInputContext::Game)
      actions.setPressed(VrAction::Attack, false);

    if (m_moveHeld && m_context == VrInputContext::Game)
      actions.move = VrVector2();

    // The crouch sneaks instead of the button
    bool crouchSneaks = m_sneak && m_sneak->physical() && m_context == VrInputContext::Game;

    if (crouchSneaks)
      actions.setPressed(VrAction::Sneak, false);

    const VrPanelPlacement* panel = nullptr;

    if (m_context == VrInputContext::Menu && input.hasActions && VrMenuCursor::pointerAllowed())
      panel = menuPanel;

    // In a dialogue and on the companion wheel X is the left laser's
    // trigger, and on the wheel A is the right one's. X only reaches the
    // game as that trigger while the left laser points at the panel; A
    // stays the gamepad's A away from the wheel's options.
    bool menu = m_context == VrInputContext::Menu;
    bool inventoryMenu = menu && state == VrGameStateKind::Menu && input.hasActions;
    auto barter = inventoryMenu ? VrMenuCursor::barterOnTop() : nullptr;
    auto container = inventoryMenu && !barter ? VrMenuCursor::containerOnTop() : nullptr;
    bool split = barter || container;
    VrBarterStep step;
    if (!barter) m_barter = {};
    if (!container) m_container = {};
    if (split) {
      panel = nullptr;
      step = (barter ? m_barter : m_container).update(actions, dt);
    }
    bool leftTrigger  = actions.isPressed(VrAction::MenuLeftTrigger);
    bool rightTrigger = actions.isPressed(VrAction::MenuRightTrigger);
    bool xClicks = vrRouteMenuX(actions, menu && !split && (m_dialogueShown || m_companionWheelShown), m_laserXHeld);
    bool aClicks = menu && !split && m_companionWheelShown
      && actions.isPressed(VrAction::MenuSelect);

    if (aClicks) {
      actions.setPressed(VrAction::MenuSelect,       false);
      actions.setPressed(VrAction::MenuRightTrigger, true);
    }

    bool minigame = m_context == VrInputContext::Menu && m_minigamePad.active;

    // A trigger a mini-game's gesture holds is neither the laser's click
    // nor the gamepad's
    if (minigame && m_minigamePad.noLeftHandTrigger)
      actions.setPressed(VrAction::MenuLeftTrigger, false);

    if (minigame && m_minigamePad.noRightHandTrigger)
      actions.setPressed(VrAction::MenuRightTrigger, false);

    bool padUsed = split || std::max(std::abs(actions.move.x), std::abs(actions.move.y)) >= NavigateThreshold;

    for (VrAction action : MenuButtons)
      padUsed |= actions.isPressed(action);

    // A mini-game's own controls are buttons of the gamepad
    padUsed |= minigame && m_minigamePad.buttons;

    const VrPanelPlacement* surface = !split && m_context == VrInputContext::Menu ? m_pointerSurface : nullptr;

    // Away from the game's buttons the triggers are the gamepad's, which
    // some menus bind to buttons of their own (the slot machine's bets)
    bool overTarget = !panel || VrMenuCursor::overTarget();

    if (minigame && m_minigamePad.decidesTarget)
      overTarget = !panel || m_minigamePad.overTarget;

    VrPointerState pointer = updatePointer(input, actions, panel, surface, padUsed, overTarget, dt, menu && m_dialogueShown);
    m_pointerSurfaceState = pointer.surface;

    // The right index finger is the mouse on the Pip-Boy's screen, where no
    // laser drives the cursor
    VrPipBoyTouchInput touch;
    touch.point   = menu && !split && m_hasTouchPoint && !pointer.cursorActive ? &m_touchPoint : nullptr;
    touch.padUsed = padUsed;
    touch.dt      = dt;
    m_touchState  = m_pipBoyTouch.update(touch);

    if (m_touchState.cursorActive) {
      pointer.cursorActive = true;
      pointer.cursor       = m_touchState.cursor;
      pointer.button       = m_touchState.button;
      pointer.rightButton  = m_touchState.rightButton;
      pointer.wheel        = m_touchState.wheel;
    }

    if (m_touchState.haptic > 0.0f)
      m_backend.applyHaptic(VrHand::Right, m_touchState.haptic, TouchHapticTime);

    if (xClicks && !leftTrigger && !pointer.triggersTaken)
      actions.setPressed(VrAction::MenuLeftTrigger, false);

    if (aClicks && !rightTrigger && !pointer.triggersTaken) {
      actions.setPressed(VrAction::MenuRightTrigger, false);
      actions.setPressed(VrAction::MenuSelect,       true);
    }

    VrGamepadHook::setCursorMode(pointer.cursorActive);
    VrMenuCursor::update(pointer);

    VrMenuNavigation navigation = m_hotKeyWheelShown ? VrMenuNavigation::HotKeyWheel : VrMenuNavigation::List;
    VrPadState pad = vrComputePadState(actions, m_context, gameBindings(), navigation);

    if (step.focus && ((barter && VrMenuCursor::focusBarter(barter, step.focus, step.tab))
        || (container && VrMenuCursor::focusContainer(container, step.focus, step.tab))))
      pad.buttons |= step.row;

    if (minigame)
      vrApplyMinigamePad(pad, m_minigamePad);

    // The game reads this pad at its next update. Once it has left the menu
    // the menu's right stick, still held to twist a lock pick, would turn
    // the player through the game's own look.
    if (m_context == VrInputContext::Menu && state == VrGameStateKind::InGame) {
      pad.thumbRightX = 0;
      pad.thumbRightY = 0;
    }

    if (m_gameAim && m_context == VrInputContext::Game)
      vrPressGameControl(pad, VrGameControl::Aim, gameBindings());

    if (m_lootListShown && m_context == VrInputContext::Game
     && !(m_lootListHand == VrHand::Right && m_rightStickTaken))
      vrApplyLootListScroll(pad, actions, m_lootListHand);

    if (crouchSneaks && m_sneak->holdsSneakControl())
      vrPressGameControl(pad, VrGameControl::Sneak, gameBindings());

    // The game switches the light once its Pip-Boy control is held long
    // enough, and does not open the Pip-Boy on that release
    if (m_filter.holdsPipBoyControl() && m_context == VrInputContext::Game)
      vrPressGameControl(pad, VrGameControl::MenuMode, gameBindings());

    VrGamepadHook::setControllerPad(input.hasActions, pad);
  }


  void VrControls::updateTerminal(
    const VrInputState&         input,
          VrActionState&        actions,
          float                 dt) {
    bool back = actions.isPressed(VrAction::MenuBack);
    m_terminalBack     = back && !m_terminalBackDown;
    m_terminalBackDown = back;

    // The sticks and buttons never take the lasers off the terminal
    m_terminalPointer = updatePointer(input, actions, m_terminalPanel, nullptr, false, true, dt);
    m_touchState      = m_pipBoyTouch.update(VrPipBoyTouchInput());

    // The console has the input: the game's cursor rests and the game's
    // menus see a gamepad at rest
    VrGamepadHook::setCursorMode(false);
    VrMenuCursor::update(VrPointerState());
    VrGamepadHook::setControllerPad(input.hasActions, VrPadState());
  }


  VrPointerState VrControls::updatePointer(
    const VrInputState&         input,
          VrActionState&        actions,
    const VrPanelPlacement*     panel,
    const VrPanelPlacement*     surface,
          bool                  padUsed,
          bool                  overTarget,
          float                 dt,
          bool                  dialogue) {
    VrPointerInput pointerInput;
    pointerInput.dialogue = dialogue;
    // The old mouse hover describes the previous hand. Only 3D minigames
    // with an explicit target test can reserve a trigger over empty space.
    pointerInput.panelClicks = panel && (!m_minigamePad.active || overTarget || panel==m_terminalPanel);
    if (panel) pointerInput.menuToken = panel==m_terminalPanel ? ~0u : VrMenuCursor::menuToken();
    pointerInput.controllers = input.controllers;
    pointerInput.dt          = dt;
    pointerInput.panel       = panel;
    pointerInput.surface     = surface;
    pointerInput.padUsed     = padUsed;
    pointerInput.overTarget  = overTarget;
    pointerInput.surfaceKeepsTriggers = m_minigamePad.active && m_minigamePad.surfaceKeepsTriggers;

    pointerInput.triggers[uint32_t(VrHand::Left)]  = actions.isPressed(VrAction::MenuLeftTrigger);
    pointerInput.triggers[uint32_t(VrHand::Right)] = actions.isPressed(VrAction::MenuRightTrigger);
    pointerInput.wheel = m_rightStickTaken ? 0.0f : actions.turn.y;

    VrPointerState pointer = m_pointer.update(pointerInput);

    // The triggers click while the lasers drive the cursor
    if (pointer.triggersTaken) {
      actions.setPressed(VrAction::MenuLeftTrigger,  false);
      actions.setPressed(VrAction::MenuRightTrigger, false);
    }

    for (uint32_t i = 0; i < VrHandCount; i++) {
      const VrPointerBeam& beam = pointer.beams[i];

      if (!beam.visible) {
        m_backend.hidePointer(VrHand(i));
        continue;
      }

      VrPointerSubmission submission;
      submission.origin = input.controllers[i].aimPose;
      submission.length = beam.length;
      submission.active = beam.active;
      m_backend.showPointer(VrHand(i), submission);
    }

    return pointer;
  }


  void VrControls::holdBodyHeading(const float* heading) {
    if (m_headLook)
      m_headLook->holdBodyHeading(heading);
  }


  void VrControls::holdLook(bool held) {
    if (m_headLook)
      m_headLook->holdLook(held);
  }


  bool VrControls::updateCamera(VrGameCameraPose& pose, float dt) {
    bool vats = m_headLook && m_headLook->adjustVatsCamera(pose);
    bool adjusted = !vats && m_headLook && m_headLook->adjustCamera(pose);
    m_cameraFollowsHead = adjusted;

    // Only a camera that follows the head is measured: not in V.A.T.S.,
    // on furniture or when dead, where it is not raised either
    if (m_sneak) {
      m_sneak->measureCamera(adjusted ? &pose : nullptr, dt);

      if (adjusted)
        m_sneak->adjustCamera(pose);
    }

    return vats || adjusted;
  }


  bool VrControls::adjustCamera(VrGameCameraPose& pose) const {
    if (m_headLook && m_headLook->adjustVatsCamera(pose))
      return true;

    bool adjusted = m_headLook && m_headLook->adjustCamera(pose);

    if (adjusted && m_sneak)
      m_sneak->adjustCamera(pose);

    return adjusted;
  }


  float VrControls::dialogueTurn(const VrVector2& stick) {
    // A speaker who began the dialogue from behind leaves its panel behind
    // the player, who turns to face them with the stick
    float turn = vrDialogueTurnStick(stick.x, stick.y);

    if (!m_loggedDialogueTurn && std::abs(turn) >= VrTurnInput::SnapPress) {
      Logger::info("VR: The turning stick turns the player in a dialogue");
      m_loggedDialogueTurn = true;
    }

    return turn;
  }


  uint32_t VrControls::turnCount() const {
    return m_headLook ? m_headLook->turnCount() : 0;
  }


  void* VrControls::takeDialogueSpeaker() {
    return m_headLook ? m_headLook->takeDialogueSpeaker() : nullptr;
  }

}
