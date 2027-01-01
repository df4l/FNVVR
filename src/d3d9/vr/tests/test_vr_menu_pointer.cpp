#include <cmath>

#include "test.h"

#include "../vr_math.h"
#include "../vr_menu_pointer.h"

using namespace dxvk;

namespace {

  constexpr float Frame = 1.0f / 90.0f;

  // A 2 x 1 m panel, 2 m in front of the origin, facing it
  VrPanelPlacement makePanel() {
    VrPanelPlacement panel;
    panel.pose.position = { 0.0f, 1.5f, -2.0f };
    panel.width  = 2.0f;
    panel.height = 1.0f;
    return panel;
  }

  // A controller at the origin, at head height, pointing at a spot
  VrControllerState pointingAt(float x, float y) {
    VrControllerState controller;
    controller.isActive = true;
    controller.aimPose.position = { 0.0f, 1.5f, 0.0f };

    VrVector3 target = { x, y, -2.0f };
    VrVector3 direction = target - controller.aimPose.position;
    float yaw   = std::atan2(-direction.x, -direction.z);
    float pitch = std::atan2(direction.y, std::hypot(direction.x, direction.z));

    controller.aimPose.orientation =
      vrQuaternionFromAxisAngle({ 0.0f, 1.0f, 0.0f }, yaw) *
      vrQuaternionFromAxisAngle({ 1.0f, 0.0f, 0.0f }, pitch);
    return controller;
  }

  VrControllerState pointingAway() {
    VrControllerState controller = pointingAt(0.0f, 1.5f);
    controller.aimPose.orientation = vrQuaternionFromAxisAngle({ 0.0f, 1.0f, 0.0f }, 3.14159265f);
    return controller;
  }

  VrPointerInput frame(const VrPanelPlacement& panel, const VrControllerState& left, const VrControllerState& right) {
    VrPointerInput input;
    input.panel = &panel;
    input.controllers[uint32_t(VrHand::Left)]  = left;
    input.controllers[uint32_t(VrHand::Right)] = right;
    input.dt = Frame;
    return input;
  }

}


TEST_CASE(ray_hits_the_panel_centre_and_corners) {
  VrPanelPlacement panel = makePanel();

  VrPanelHit centre = vrIntersectPanel(pointingAt(0.0f, 1.5f).aimPose, panel);
  CHECK(centre.hit);
  CHECK_NEAR(centre.uv.x, 0.5f, 1e-4);
  CHECK_NEAR(centre.uv.y, 0.5f, 1e-4);
  CHECK_NEAR(centre.distance, 2.0f, 1e-4);

  VrPanelHit topLeft = vrIntersectPanel(pointingAt(-0.9f, 1.9f).aimPose, panel);
  CHECK(topLeft.hit);
  CHECK_NEAR(topLeft.uv.x, 0.05f, 1e-4);
  CHECK_NEAR(topLeft.uv.y, 0.1f, 1e-4);
}


TEST_CASE(ray_misses_outside_and_behind_the_panel) {
  VrPanelPlacement panel = makePanel();

  CHECK(!vrIntersectPanel(pointingAt(1.2f, 1.5f).aimPose, panel).hit);
  CHECK(!vrIntersectPanel(pointingAway().aimPose, panel).hit);

  // From behind the panel, looking at its back
  VrPose behind;
  behind.position = { 0.0f, 1.5f, -3.0f };
  behind.orientation = vrQuaternionFromAxisAngle({ 0.0f, 1.0f, 0.0f }, 3.14159265f);
  CHECK(!vrIntersectPanel(behind, panel).hit);
}


TEST_CASE(pointer_drives_the_cursor_while_pointing_at_the_panel) {
  VrPanelPlacement panel = makePanel();
  VrMenuPointer pointer;

  VrPointerState state = pointer.update(frame(panel, pointingAway(), pointingAt(0.5f, 1.5f)));
  CHECK(state.cursorActive);
  CHECK(state.triggersTaken);
  CHECK_NEAR(state.cursor.x, 0.75f, 1e-4);
  CHECK(state.beams[uint32_t(VrHand::Right)].visible);
  CHECK(state.beams[uint32_t(VrHand::Right)].active);
  CHECK(!state.beams[uint32_t(VrHand::Left)].visible);

  VrPointerInput input = frame(panel, pointingAway(), pointingAt(0.5f, 1.5f));
  input.triggers[uint32_t(VrHand::Right)] = true;
  CHECK(pointer.update(input).button);

  state = pointer.update(frame(panel, pointingAway(), pointingAway()));
  CHECK(!state.cursorActive);
  CHECK(!state.triggersTaken);
  CHECK(!state.beams[uint32_t(VrHand::Right)].visible);
}


TEST_CASE(pointer_switches_hands_on_a_trigger_press) {
  VrPanelPlacement panel = makePanel();
  VrMenuPointer pointer;

  VrPointerState state = pointer.update(frame(panel, pointingAt(-0.5f, 1.5f), pointingAt(0.5f, 1.5f)));
  CHECK(state.beams[uint32_t(VrHand::Right)].active);
  CHECK(!state.beams[uint32_t(VrHand::Left)].active);
  CHECK(state.beams[uint32_t(VrHand::Left)].visible);

  VrPointerInput input = frame(panel, pointingAt(-0.5f, 1.5f), pointingAt(0.5f, 1.5f));
  input.triggers[uint32_t(VrHand::Left)] = true;
  state = pointer.update(input);
  CHECK(state.beams[uint32_t(VrHand::Left)].active);
  CHECK(state.button);
  CHECK_NEAR(state.cursor.x, 0.25f, 1e-4);

  // The other hand takes over when the active one leaves the panel
  state = pointer.update(frame(panel, pointingAway(), pointingAt(0.5f, 1.5f)));
  CHECK(state.beams[uint32_t(VrHand::Right)].active);
}


TEST_CASE(pointer_gives_way_to_the_gamepad_until_the_laser_moves) {
  VrPanelPlacement panel = makePanel();
  VrMenuPointer pointer;

  CHECK(pointer.update(frame(panel, pointingAway(), pointingAt(0.0f, 1.5f))).cursorActive);

  VrPointerInput input = frame(panel, pointingAway(), pointingAt(0.0f, 1.5f));
  input.padUsed = true;
  VrPointerState state = pointer.update(input);
  CHECK(!state.cursorActive);
  CHECK(!state.triggersTaken);
  CHECK(state.beams[uint32_t(VrHand::Right)].visible);

  // A small movement does not take the menus back, a larger one does
  CHECK(!pointer.update(frame(panel, pointingAway(), pointingAt(0.02f, 1.5f))).cursorActive);
  CHECK(pointer.update(frame(panel, pointingAway(), pointingAt(0.1f, 1.5f))).cursorActive);

  // A trigger press takes them back without movement
  input.padUsed = true;
  pointer.update(input);
  input.padUsed = false;
  input.triggers[uint32_t(VrHand::Right)] = true;
  CHECK(pointer.update(input).cursorActive);
}


TEST_CASE(pointer_leaves_the_trigger_to_the_gamepad_away_from_buttons) {
  VrPanelPlacement panel = makePanel();
  VrMenuPointer pointer;

  VrPointerInput input = frame(panel, pointingAway(), pointingAt(0.0f, 1.5f));
  input.overTarget = false;
  CHECK(pointer.update(input).cursorActive);

  // Over nothing to click the press is the gamepad's, as long as it is held
  input.triggers[uint32_t(VrHand::Right)] = true;
  VrPointerState state = pointer.update(input);
  CHECK(!state.cursorActive);
  CHECK(!state.triggersTaken);
  CHECK(!state.button);

  state = pointer.update(frame(panel, pointingAway(), pointingAt(0.1f, 1.5f)));
  CHECK(state.cursorActive);

  input = frame(panel, pointingAway(), pointingAt(0.1f, 1.5f));
  input.overTarget = false;
  input.triggers[uint32_t(VrHand::Right)] = true;
  state = pointer.update(input);
  CHECK(!state.cursorActive);
  CHECK(!state.triggersTaken);

  // Released, the laser takes the menus back once it moves, and a press
  // over a button clicks it
  state = pointer.update(frame(panel, pointingAway(), pointingAt(0.3f, 1.5f)));
  CHECK(state.cursorActive);

  input = frame(panel, pointingAway(), pointingAt(0.3f, 1.5f));
  input.triggers[uint32_t(VrHand::Right)] = true;
  state = pointer.update(input);
  CHECK(state.cursorActive);
  CHECK(state.triggersTaken);
  CHECK(state.button);
}


TEST_CASE(pointer_wheel_scrolls_one_notch_then_repeats) {
  VrPanelPlacement panel = makePanel();
  VrMenuPointer pointer;

  VrPointerInput input = frame(panel, pointingAway(), pointingAt(0.0f, 1.5f));
  input.wheel = -1.0f;

  int32_t total = 0;
  uint32_t notches = 0;

  for (float t = 0.0f; t < 0.35f; t += Frame) {
    int32_t wheel = pointer.update(input).wheel;
    total += wheel;
    notches += wheel ? 1 : 0;
  }

  CHECK(notches == 3);
  CHECK(total == -3 * VrMenuPointer::WheelNotch);

  input.wheel = 0.2f;
  CHECK(pointer.update(input).wheel == 0);
}


TEST_CASE(pointer_is_off_without_a_panel) {
  VrMenuPointer pointer;

  VrPointerInput input;
  input.controllers[uint32_t(VrHand::Right)] = pointingAt(0.0f, 1.5f);
  input.triggers[uint32_t(VrHand::Right)] = true;

  VrPointerState state = pointer.update(input);
  CHECK(!state.cursorActive);
  CHECK(!state.button);
  CHECK(!state.beams[uint32_t(VrHand::Right)].visible);
}


TEST_CASE(a_surface_is_pointed_at_where_the_panel_is_not) {
  VrMenuPointer pointer;

  VrPanelPlacement panel = makePanel();
  VrPanelPlacement surface = panel;
  surface.pose.position.y = -1.0f;

  VrPointerInput input;
  input.panel   = &panel;
  input.surface = &surface;
  input.dt      = Frame;

  // On the surface, below the panel: no cursor, the laser shows, the
  // trigger belongs to the pointer
  input.controllers[1] = pointingAt(0.0f, -1.0f);
  VrPointerState state = pointer.update(input);

  CHECK(state.surface.hit);
  CHECK(!state.cursorActive);
  CHECK(state.beams[1].visible);
  CHECK(state.triggersTaken);
  CHECK(state.surface.hand == VrHand::Right);
  CHECK(!state.surface.trigger);

  input.triggers[1] = true;
  state = pointer.update(input);
  CHECK(state.surface.trigger);

  // The panel comes first
  input.triggers[1] = false;
  input.controllers[1] = pointingAt(0.0f, 1.5f);
  state = pointer.update(input);
  CHECK(!state.surface.hit);
  CHECK(state.cursorActive);
}


TEST_CASE(a_surface_can_leave_the_triggers_to_the_gamepad) {
  VrMenuPointer pointer;

  VrPanelPlacement panel = makePanel();
  VrPanelPlacement surface = panel;
  surface.pose.position.y = -1.0f;

  VrPointerInput input;
  input.panel   = &panel;
  input.surface = &surface;
  input.surfaceKeepsTriggers = true;
  input.dt      = Frame;

  // The roulette's felt: the laser moves the selector, the triggers stay
  // the menu's RT and LT (issue #35)
  input.controllers[1] = pointingAt(0.0f, -1.0f);
  input.triggers[1] = true;
  VrPointerState state = pointer.update(input);

  CHECK(state.surface.hit);
  CHECK(state.beams[1].visible);
  CHECK(!state.triggersTaken);

  // On the panel the lasers still click
  input.triggers[1] = false;
  input.controllers[1] = pointingAt(0.0f, 1.5f);
  state = pointer.update(input);
  CHECK(state.cursorActive);
  CHECK(state.triggersTaken);
}


TEST_CASE(dialogue_accepts_single_frame_taps_from_either_visible_hand) {
  VrMenuPointer pointer;
  auto panel = makePanel();
  auto in = frame(panel, pointingAt(-0.5f, 1.5f), pointingAt(0.5f, 1.5f));
  in.dialogue = true;
  in.overTarget = false; // Previous mouse position was over empty space.
  auto hover = pointer.update(in);
  CHECK(hover.panelHits[0].hit && hover.panelHits[1].hit);
  for (unsigned hand : {0u, 1u}) {
    float x = hand ? 0.75f : 0.25f;
    in.triggers[hand] = true;
    auto aim = pointer.update(in);
    CHECK(aim.cursorActive && aim.triggersTaken && !aim.button);
    CHECK_NEAR(aim.cursor.x, x, 1e-4);
    in.triggers[hand] = false;
    auto down = pointer.update(in);
    CHECK(down.button);
    CHECK_NEAR(down.cursor.x, x, 1e-4);
    auto up = pointer.update(in);
    CHECK(up.cursorActive && !up.button);
    CHECK_NEAR(up.cursor.x, x, 1e-4);
  }
}


TEST_CASE(dialogue_second_trigger_and_hand_motion_cannot_steal_a_reply) {
  VrMenuPointer pointer;
  auto panel = makePanel();
  auto in = frame(panel, pointingAt(-0.5f, 1.5f), pointingAt(0.5f, 1.5f));
  in.dialogue = true;
  in.triggers[0] = true;
  pointer.update(in);
  in.controllers[0] = pointingAt(-0.5f, 1.8f);
  in.triggers[1] = true;
  CHECK(pointer.update(in).button);
  in.triggers[0] = false;
  auto up = pointer.update(in);
  CHECK(!up.button);
  CHECK_NEAR(up.cursor.x, 0.25f, 1e-4);
  CHECK_NEAR(up.cursor.y, 0.5f, 1e-4);
  CHECK(!pointer.update(in).button);
}


TEST_CASE(dialogue_cancels_on_tracking_loss_or_menu_change) {
  auto panel = makePanel();
  for (bool lost : {false, true}) {
    VrMenuPointer pointer;
    auto in = frame(panel, pointingAt(-0.5f, 1.5f), pointingAt(0.5f, 1.5f));
    in.dialogue = true;
    in.triggers[0] = true;
    pointer.update(in);
    CHECK(pointer.update(in).button);
    in.dialogue = lost;
    in.controllers[0].isActive = !lost;
    in.triggers[0] = false;
    auto cancel = pointer.update(in);
    CHECK(!cancel.cursorActive && !cancel.button);
    CHECK(!cancel.panelHits[0].hit);
    CHECK(!pointer.update(in).button);
  }
}


TEST_CASE(simultaneous_dialogue_triggers_send_one_click) {
  VrMenuPointer pointer;
  auto panel = makePanel();
  auto in = frame(panel, pointingAt(-0.5f, 1.5f), pointingAt(0.5f, 1.5f));
  in.dialogue = true;
  in.triggers = { true, true };
  auto aim = pointer.update(in);
  CHECK(!aim.button);
  in.triggers = {};
  auto down = pointer.update(in);
  CHECK(down.button);
  auto up = pointer.update(in);
  CHECK(!up.button);
  CHECK_NEAR(aim.cursor.x, down.cursor.x, 1e-4);
  CHECK_NEAR(up.cursor.x, down.cursor.x, 1e-4);
  CHECK(!pointer.update(in).button);
}

TEST_CASE(menu_both_lasers_can_click_after_an_empty_hover) {
  VrMenuPointer pointer;
  auto panel=makePanel();
  auto in=frame(panel,pointingAt(-.5f,1.5f),pointingAt(.5f,1.5f));
  in.panelClicks=true;
  in.overTarget=false;
  for (auto hand:{0u,1u}) {
    auto hover=pointer.update(in);
    CHECK(hover.panelHits[0].hit && hover.panelHits[1].hit);
    in.triggers[hand]=true;
    auto aim=pointer.update(in);
    CHECK(aim.triggersTaken && !aim.button);
    CHECK_NEAR(aim.cursor.x,hand?.75f:.25f,1e-4);
    in.triggers[hand]=false;
    auto down=pointer.update(in);
    auto up=pointer.update(in);
    CHECK(down.button && !up.button);
    CHECK_NEAR(up.cursor.x,aim.cursor.x,1e-4);
  }
}

TEST_CASE(menu_slider_tracks_only_the_owner_and_cancels_on_menu_change) {
  VrMenuPointer pointer;
  auto panel=makePanel();
  auto in=frame(panel,pointingAt(-.5f,1.5f),pointingAt(.5f,1.5f));
  in.panelClicks=true;
  in.menuToken=13;
  in.triggers[0]=true;
  pointer.update(in);
  CHECK(pointer.update(in).button);
  in.controllers[0]=pointingAt(0,1.5f);
  in.triggers[1]=true;
  auto drag=pointer.update(in);
  CHECK_NEAR(drag.cursor.x,.5f,1e-4);
  CHECK(drag.button);
  in.menuToken=14;
  auto cancelled=pointer.update(in);
  CHECK(!cancelled.button && !cancelled.cursorActive);
  CHECK(!pointer.update(in).button);
}

TEST_CASE(table_press_beats_a_passive_laser_on_the_menu) {
  VrMenuPointer pointer;
  auto panel=makePanel();
  auto table=panel;
  table.pose.position.y=-1;
  auto in=frame(panel,pointingAt(0,-1),pointingAt(.5f,1.5f));
  in.panelClicks=true;
  in.surface=&table;
  in.triggers[0]=true;
  auto press=pointer.update(in);
  CHECK(press.surface.hit && press.surface.trigger && press.surface.hand==VrHand::Left);
  CHECK(!press.button && !press.cursorActive);
}
