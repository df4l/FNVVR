#include <cstring>

#include "test.h"

#include "../vr_controller_pad.h"
#include "../vr_virtual_gamepad.h"

using namespace dxvk;

namespace {

  // The vanilla Xbox layout: RT attacks, LT aims, A activates, Y jumps,
  // X reloads, B opens the Pip-Boy, Back opens the wait menu
  struct Bindings {
    uint8_t codes[VrGameControl::Count];

    Bindings() {
      std::memset(codes, 0xFF, sizeof(codes));
      codes[VrGameControl::Attack]    = 0x11;
      codes[VrGameControl::Aim]       = 0x10;
      codes[VrGameControl::Activate]  = 0x0A;
      codes[VrGameControl::Jump]      = 0x0D;
      codes[VrGameControl::ReadyItem] = 0x0C;
      codes[VrGameControl::MenuMode]  = 0x0B;
      codes[VrGameControl::Sneak]     = 0x08;
      codes[VrGameControl::Vats]      = 0x0F;
      codes[VrGameControl::SleepWait] = 0x07;
    }
  };

}


TEST_CASE(game_actions_press_the_bound_inputs) {
  Bindings bindings;
  VrActionState actions;
  actions.setPressed(VrAction::Attack, true);
  actions.setPressed(VrAction::Jump, true);
  actions.setPressed(VrAction::Sneak, true);
  actions.setPressed(VrAction::Vats, true);

  VrPadState pad = vrComputePadState(actions, VrInputContext::Game, bindings.codes);
  CHECK(pad.rightTrigger == 0xFF);
  CHECK(pad.leftTrigger == 0);
  CHECK(pad.buttons == (VrGamepadButton::Y | VrGamepadButton::LeftThumb | VrGamepadButton::LeftShoulder));
}


TEST_CASE(wait_presses_the_bound_input) {
  Bindings bindings;
  VrActionState actions;
  actions.setPressed(VrAction::Wait, true);

  VrPadState pad = vrComputePadState(actions, VrInputContext::Game, bindings.codes);
  CHECK(pad.buttons == VrGamepadButton::Back);
}


TEST_CASE(two_hand_grip_does_not_aim) {
  Bindings bindings;
  VrActionState actions;
  actions.setPressed(VrAction::TwoHandGrip, true);

  VrPadState pad = vrComputePadState(actions, VrInputContext::Game, bindings.codes);
  CHECK(pad.buttons == 0);
  CHECK(pad.leftTrigger == 0 && pad.rightTrigger == 0);
}


TEST_CASE(game_control_presses_its_binding) {
  Bindings bindings;
  VrPadState pad;

  vrPressGameControl(pad, VrGameControl::Aim, bindings.codes);
  CHECK(pad.leftTrigger == 0xFF);

  VrPadState unbound;
  vrPressGameControl(unbound, VrGameControl::Grab, bindings.codes);
  vrPressGameControl(unbound, VrGameControl::Aim, nullptr);
  CHECK(unbound.buttons == 0 && unbound.leftTrigger == 0);
}


TEST_CASE(unbound_controls_press_nothing) {
  Bindings bindings;
  VrActionState actions;
  actions.setPressed(VrAction::Grab, true);

  VrPadState pad = vrComputePadState(actions, VrInputContext::Game, bindings.codes);
  CHECK(pad.buttons == 0);
  CHECK(pad.leftTrigger == 0 && pad.rightTrigger == 0);
}


TEST_CASE(pause_is_start_and_move_is_the_left_stick) {
  VrActionState actions;
  actions.setPressed(VrAction::Pause, true);
  actions.move = { -1.0f, 0.5f };
  actions.turn = { 1.0f, 0.0f };

  VrPadState pad = vrComputePadState(actions, VrInputContext::Game, nullptr);
  CHECK(pad.buttons == VrGamepadButton::Start);
  CHECK(pad.thumbLeftX == -32767);
  CHECK(pad.thumbLeftY == 16384);
  CHECK(pad.thumbRightX == 0);
}


TEST_CASE(menu_actions_press_the_menu_buttons) {
  VrActionState actions;
  actions.setPressed(VrAction::MenuSelect, true);
  actions.setPressed(VrAction::MenuNext, true);

  // Game actions are ignored in menus
  actions.setPressed(VrAction::Attack, true);

  VrPadState pad = vrComputePadState(actions, VrInputContext::Menu, nullptr);
  CHECK(pad.buttons == (VrGamepadButton::A | VrGamepadButton::RightShoulder));
  CHECK(pad.rightTrigger == 0);
}


TEST_CASE(menu_triggers_press_the_gamepad_triggers) {
  VrActionState actions;
  actions.setPressed(VrAction::MenuRightTrigger, true);

  VrPadState pad = vrComputePadState(actions, VrInputContext::Menu, nullptr);
  CHECK(pad.rightTrigger == 0xFF);
  CHECK(pad.leftTrigger == 0);
  CHECK(pad.buttons == 0);

  actions.setPressed(VrAction::MenuLeftTrigger, true);
  CHECK(vrComputePadState(actions, VrInputContext::Menu, nullptr).leftTrigger == 0xFF);
}


TEST_CASE(menu_navigation_presses_the_dominant_dpad_direction) {
  VrActionState actions;

  actions.move = { 0.2f, 0.3f };
  CHECK(vrComputePadState(actions, VrInputContext::Menu, nullptr).buttons == 0);

  actions.move = { 0.6f, -0.8f };
  CHECK(vrComputePadState(actions, VrInputContext::Menu, nullptr).buttons == VrGamepadButton::DpadDown);

  actions.move = { -0.9f, 0.4f };
  VrPadState pad = vrComputePadState(actions, VrInputContext::Menu, nullptr);
  CHECK(pad.buttons == VrGamepadButton::DpadLeft);
}


TEST_CASE(hotkey_wheel_takes_the_dpad_with_its_diagonals) {
  VrActionState actions;
  actions.setPressed(VrAction::MenuNext, true);
  auto buttons = [&] (VrVector2 stick) {
    actions.move = stick;
    return vrComputePadState(actions, VrInputContext::Menu, nullptr, VrMenuNavigation::HotKeyWheel).buttons;
  };

  constexpr uint16_t Rb = VrGamepadButton::RightShoulder;

  CHECK(buttons({ 0.0f, -0.3f }) == Rb);
  CHECK(buttons({ 0.0f, -0.8f }) == (Rb | VrGamepadButton::DpadDown));
  CHECK(buttons({ -0.6f, -0.6f }) == (Rb | VrGamepadButton::DpadDown | VrGamepadButton::DpadLeft));
  CHECK(buttons({ 0.6f, 0.6f }) == (Rb | VrGamepadButton::DpadUp | VrGamepadButton::DpadRight));
  // 20 degrees off the right is still right alone
  CHECK(buttons({ 0.94f, 0.34f }) == (Rb | VrGamepadButton::DpadRight));

  // The list does not see the stick
  VrPadState pad = vrComputePadState(actions, VrInputContext::Menu, nullptr, VrMenuNavigation::HotKeyWheel);
  CHECK(pad.thumbLeftX == 0);
  CHECK(pad.thumbLeftY == 0);
}


TEST_CASE(menu_sticks_are_passed_on) {
  VrActionState actions;
  actions.move = { -1.0f, 0.5f };
  actions.turn = { 0.5f, -1.0f };

  VrPadState pad = vrComputePadState(actions, VrInputContext::Menu, nullptr);
  CHECK(pad.thumbLeftX == -32767);
  CHECK(pad.thumbLeftY == 16384);
  CHECK(pad.thumbRightX == 16384);
  CHECK(pad.thumbRightY == -32767);
}


TEST_CASE(button_icons_match_the_hud_prompt) {
  CHECK(vrButtonIconForInput(0x0A) == 9);
  CHECK(vrButtonIconForInput(VrGamepadInput::X) == 11);
  CHECK(vrButtonIconForInput(0x11) == 14);
  CHECK(vrButtonIconForInput(0x07) == 0);
  CHECK(vrButtonIconForInput(0xFF) == 0);
}


TEST_CASE(minigame_controls_change_the_gamepad) {
  VrPadState pad;
  pad.buttons      = VrGamepadButton::LeftShoulder | VrGamepadButton::X;
  pad.leftTrigger  = 0xFF;
  pad.thumbLeftX   = 1000;
  pad.thumbRightX  = 2000;

  VrMinigamePad minigame;
  vrApplyMinigamePad(pad, minigame);

  CHECK(pad.buttons == (VrGamepadButton::LeftShoulder | VrGamepadButton::X));
  CHECK(pad.leftTrigger == 0xFF);
  CHECK(pad.thumbLeftX == 1000);

  minigame.buttons     = VrGamepadButton::A;
  minigame.driveLeftX  = true;
  minigame.leftX       = 1.0f;
  minigame.driveRightX = true;
  minigame.rightX      = -1.0f;
  minigame.noTriggers  = true;
  minigame.noShoulders = true;
  vrApplyMinigamePad(pad, minigame);

  CHECK(pad.buttons == (VrGamepadButton::X | VrGamepadButton::A));
  CHECK(pad.leftTrigger == 0);
  CHECK(pad.thumbLeftX == 32767);
  CHECK(pad.thumbRightX <= -32767);

  minigame = VrMinigamePad();
  minigame.buttons      = VrGamepadButton::A;
  minigame.noButtons    = VrGamepadButton::B | VrGamepadButton::A;
  minigame.noTriggers   = true;
  minigame.rightTrigger = true;
  pad.buttons = VrGamepadButton::B | VrGamepadButton::Y;
  pad.leftTrigger = 0xFF;
  vrApplyMinigamePad(pad, minigame);

  CHECK(pad.buttons == (VrGamepadButton::Y | VrGamepadButton::A));
  CHECK(pad.leftTrigger == 0);
  CHECK(pad.rightTrigger == 0xFF);
}


TEST_CASE(roulette_nudge_leaves_the_left_trigger_alone) {
  // The interface reads LT only in a frame without a new stick direction
  // (issue #35): the selector's nudge stops while LT is held
  VrMinigamePad minigame;
  minigame.driveLeftX = true;
  minigame.leftX      = 0.25f;
  minigame.leftXYieldsToLeftTrigger = true;

  VrPadState pad;
  vrApplyMinigamePad(pad, minigame);
  CHECK(pad.thumbLeftX > 7849);

  pad = VrPadState();
  pad.leftTrigger = 0xFF;
  vrApplyMinigamePad(pad, minigame);
  CHECK(pad.thumbLeftX == 0);
  CHECK(pad.leftTrigger == 0xFF);

  // RT, read before the stick, keeps the nudge
  pad = VrPadState();
  pad.rightTrigger = 0xFF;
  vrApplyMinigamePad(pad, minigame);
  CHECK(pad.thumbLeftX > 7849);
}


TEST_CASE(loot_list_scrolls_with_the_stick_of_its_hand) {
  VrActionState actions;
  actions.move = { 0.1f, 0.9f };
  actions.turn = { 0.2f, -0.7f };

  // At the right hand: the right stick scrolls, the left one still moves
  VrPadState pad = vrComputePadState(actions, VrInputContext::Game, nullptr);
  vrApplyLootListScroll(pad, actions, VrHand::Right);
  CHECK(pad.buttons == VrGamepadButton::DpadDown);
  CHECK(pad.thumbLeftY > 0);

  // At the left hand: the left stick scrolls and no longer moves forwards
  pad = vrComputePadState(actions, VrInputContext::Game, nullptr);
  vrApplyLootListScroll(pad, actions, VrHand::Left);
  CHECK(pad.buttons == VrGamepadButton::DpadUp);
  CHECK(pad.thumbLeftY == 0);
  CHECK(pad.thumbLeftX > 0);

  // A stick pushed mostly sideways or barely tilted does not scroll
  actions.turn = { 0.8f, 0.6f };
  pad = VrPadState();
  vrApplyLootListScroll(pad, actions, VrHand::Right);
  CHECK(pad.buttons == 0);

  actions.turn = { 0.0f, 0.3f };
  vrApplyLootListScroll(pad, actions, VrHand::Right);
  CHECK(pad.buttons == 0);
}


TEST_CASE(barter_gets_fresh_x_even_with_dialogue_underneath) {
  bool held = false;
  VrActionState actions;
  actions.setPressed(VrAction::MenuAlternate, true);
  CHECK(vrRouteMenuX(actions, true, held));
  CHECK(actions.isPressed(VrAction::MenuLeftTrigger));
  CHECK(!actions.isPressed(VrAction::MenuAlternate));

  for (bool down : {true, false, true}) {
    actions = VrActionState();
    actions.setPressed(VrAction::MenuAlternate, down);
    bool fresh = down && !held;
    CHECK(!vrRouteMenuX(actions, false, held));
    auto pad = vrComputePadState(actions, VrInputContext::Menu, nullptr);
    CHECK(pad.buttons == (fresh ? VrGamepadButton::X : 0));
    CHECK(!pad.leftTrigger);
  }
}
