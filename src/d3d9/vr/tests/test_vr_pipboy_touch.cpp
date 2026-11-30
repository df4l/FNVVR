#include <cmath>

#include "test.h"

#include "../vr_pipboy_touch.h"

using namespace dxvk;

namespace {

  constexpr float Frame = 1.0f / 90.0f;

  /**
   * \brief A screen 8 units wide and 6 high in the XY plane, facing +Z,
   *    u growing along +X and v growing along -Y (texture top at +Y)
   */
  VrTouchScreen flatScreen() {
    const VrVector3 positions[] = {
      { -4.0f,  3.0f, 0.0f }, {  4.0f,  3.0f, 0.0f },
      { -4.0f, -3.0f, 0.0f }, {  4.0f, -3.0f, 0.0f } };
    const VrVector2 uvs[] = {
      { 0.0f, 0.0f }, { 1.0f, 0.0f },
      { 0.0f, 1.0f }, { 1.0f, 1.0f } };
    return vrFitTouchScreen(positions, uvs, 4);
  }

  VrPipBoyTouchPoint onScreen(float distance, float u, float v) {
    VrPipBoyTouchPoint point;
    point.distance = distance;
    point.uv       = { u, v };
    point.inside   = u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f;
    point.plane    = { (u - 0.5f) * 0.08f, (v - 0.5f) * 0.06f };
    point.surface  = { u, v, 0.0f };
    return point;
  }

  VrPipBoyTouchPoint onMap(float distance, float u, float v) {
    VrPipBoyTouchPoint point = onScreen(distance, u, v);
    point.map = true;
    return point;
  }

  VrPipBoyTouchState step(VrPipBoyTouch& touch, const VrPipBoyTouchPoint& point, bool padUsed = false) {
    VrPipBoyTouchInput input;
    input.point   = &point;
    input.padUsed = padUsed;
    input.dt      = Frame;
    return touch.update(input);
  }

}


TEST_CASE(touch_screen_fits_plane_and_texture) {
  VrTouchScreen screen = flatScreen();
  CHECK(screen.valid);
  CHECK_NEAR(screen.normal.z, 1.0f, 1e-5);
  CHECK_NEAR(screen.uv0.x, 0.5f, 1e-5);
  CHECK_NEAR(screen.uv0.y, 0.5f, 1e-5);
  CHECK_NEAR(screen.uAxis.x, 1.0f, 1e-5);
  CHECK_NEAR(screen.vAxis.y, -1.0f, 1e-5);

  VrTouchScreenPoint point = vrPointOnScreen(screen, { 2.0f, 1.5f, 0.5f });
  CHECK_NEAR(point.distance, 0.5f, 1e-5);
  CHECK_NEAR(point.uv.x, 0.75f, 1e-5);
  CHECK_NEAR(point.uv.y, 0.25f, 1e-5);
  CHECK_NEAR(point.plane.x, 2.0f, 1e-5);
  CHECK_NEAR(point.plane.y, -1.5f, 1e-5);
  CHECK_NEAR(point.surface.z, 0.0f, 1e-5);
  CHECK(point.inside);

  // Behind the screen and off its side
  point = vrPointOnScreen(screen, { 5.0f, 0.0f, -1.0f });
  CHECK_NEAR(point.distance, -1.0f, 1e-5);
  CHECK(!point.inside);

  VrTouchScreen flipped = vrFlipTouchScreen(screen);
  CHECK_NEAR(vrPointOnScreen(flipped, { 0.0f, 0.0f, 0.5f }).distance, -0.5f, 1e-5);
}


TEST_CASE(touch_screen_rejects_degenerate_meshes) {
  const VrVector3 line[] = { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 2.0f, 0.0f, 0.0f } };
  const VrVector2 uvs[]  = { { 0.0f, 0.0f }, { 0.5f, 0.0f }, { 1.0f, 0.0f } };
  CHECK(!vrFitTouchScreen(line, uvs, 3).valid);

  // Texture coordinates that do not vary, or only along one line
  const VrVector3 flat[] = { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } };
  const VrVector2 same[] = { { 0.5f, 0.5f }, { 0.5f, 0.5f }, { 0.5f, 0.5f } };
  CHECK(!vrFitTouchScreen(flat, same, 3).valid);
  CHECK(!vrFitTouchScreen(flat, uvs, 3).valid);

  CHECK(!vrFitTouchScreen(flat, nullptr, 3).valid);
}


TEST_CASE(touch_screen_follows_the_glass_bulge) {
  // A 3 x 3 grid on z = 1 - (x² + y²) / 16, as the flat screen above
  VrVector3 positions[9];
  VrVector2 uvs[9];

  for (uint32_t i = 0; i < 9; i++) {
    float x = -4.0f + 4.0f * float(i % 3);
    float y =  3.0f - 3.0f * float(i / 3);
    positions[i] = { x, y, 1.0f - (x * x + y * y) / 16.0f };
    uvs[i]       = { (x + 4.0f) / 8.0f, (3.0f - y) / 6.0f };
  }

  VrTouchScreen screen = vrFitTouchScreen(positions, uvs, 9);
  CHECK(screen.valid);
  CHECK_NEAR(screen.normal.z, 1.0f, 1e-5);
  CHECK(screen.bulge > 1.0f);

  VrTouchScreenPoint point = vrPointOnScreen(screen, { 0.0f, 0.0f, 2.0f });
  CHECK_NEAR(point.distance, 1.0f, 1e-4);
  CHECK_NEAR(point.surface.z, 1.0f, 1e-4);

  point = vrPointOnScreen(screen, { 4.0f, -3.0f, 1.0f });
  CHECK_NEAR(point.distance, 1.5625f, 1e-4);
  CHECK_NEAR(point.uv.x, 1.0f, 1e-5);
  CHECK_NEAR(point.uv.y, 1.0f, 1e-5);

  // The other side bulges the other way
  point = vrPointOnScreen(vrFlipTouchScreen(screen), { 0.0f, 0.0f, 2.0f });
  CHECK_NEAR(point.distance, -1.0f, 1e-4);
}


TEST_CASE(touch_hover_moves_cursor_and_aims_at_screen) {
  VrPipBoyTouch touch;

  VrPipBoyTouchState state = step(touch, onScreen(0.2f, 0.3f, 0.4f));
  CHECK(!state.cursorActive);
  CHECK(state.aim.kind == VrPipBoyAimKind::None);

  state = step(touch, onScreen(0.05f, 0.3f, 0.4f));
  CHECK(state.cursorActive);
  CHECK(!state.button);
  CHECK(state.aim.kind == VrPipBoyAimKind::Screen);
  CHECK_NEAR(state.cursor.x, 0.3f, 1e-6);
  CHECK_NEAR(state.cursor.y, 0.4f, 1e-6);

  // Away again: the finger keeps the cursor, the pick sees nothing
  state = step(touch, onScreen(0.3f, 0.3f, 0.4f));
  CHECK(state.cursorActive);
  CHECK(state.aim.kind == VrPipBoyAimKind::None);

  // The gamepad takes it back
  state = step(touch, onScreen(0.3f, 0.3f, 0.4f), true);
  CHECK(!state.cursorActive);
}


TEST_CASE(touch_tap_clicks_where_it_touched) {
  VrPipBoyTouch touch;
  step(touch, onScreen(0.03f, 0.6f, 0.2f));

  VrPipBoyTouchState state = step(touch, onScreen(0.002f, 0.6f, 0.2f));
  CHECK(!state.button);
  CHECK(state.haptic > 0.0f);
  CHECK(state.aim.kind == VrPipBoyAimKind::Screen);

  // Pushed a little through, moved a hair: still the same touch
  state = step(touch, onScreen(-0.01f, 0.605f, 0.2f));
  CHECK(!state.button);
  CHECK_NEAR(state.cursor.x, 0.6f, 1e-6);

  // Lifted: pressed on this frame, released on the next, where it touched
  state = step(touch, onScreen(0.03f, 0.61f, 0.2f));
  CHECK(state.button);
  CHECK_NEAR(state.aim.surface.x, 0.6f, 1e-6);

  state = step(touch, onScreen(0.03f, 0.61f, 0.2f));
  CHECK(!state.button);
  CHECK_NEAR(state.aim.surface.x, 0.6f, 1e-6);

  state = step(touch, onScreen(0.03f, 0.61f, 0.2f));
  CHECK(!state.button);
  CHECK_NEAR(state.aim.surface.x, 0.61f, 1e-6);
}


TEST_CASE(touch_is_kept_while_pushed_deep) {
  VrPipBoyTouch touch;
  step(touch, onScreen(0.03f, 0.4f, 0.4f));
  step(touch, onScreen(0.005f, 0.4f, 0.4f));

  // The controller goes far through the glass, the drawn hand stays on it
  VrPipBoyTouchState state = step(touch, onScreen(-0.12f, 0.4f, 0.4f));
  CHECK(!state.button);
  CHECK(state.aim.kind == VrPipBoyAimKind::Screen);

  state = step(touch, onScreen(0.0f, 0.4f, 0.4f));
  CHECK(!state.button);

  state = step(touch, onScreen(0.03f, 0.4f, 0.4f));
  CHECK(state.button);
}


TEST_CASE(touch_needs_finger_from_the_front) {
  VrPipBoyTouch touch;

  // A hand coming from behind or straight onto the glass does not touch
  VrPipBoyTouchState state = step(touch, onScreen(-0.02f, 0.5f, 0.5f));
  CHECK(state.haptic == 0.0f);
  state = step(touch, onScreen(0.0f, 0.5f, 0.5f));
  CHECK(state.haptic == 0.0f);
  state = step(touch, onScreen(0.03f, 0.5f, 0.5f));
  state = step(touch, onScreen(0.03f, 0.5f, 0.5f));
  CHECK(!state.button);
}


TEST_CASE(touch_slide_scrolls_without_clicking) {
  VrPipBoyTouch touch;
  step(touch, onScreen(0.03f, 0.5f, 0.5f));
  step(touch, onScreen(0.0f, 0.5f, 0.5f));

  int32_t wheel = 0;

  // Slide down 3 cm along the screen (v grows downwards)
  for (uint32_t i = 1; i <= 10; i++) {
    float v = 0.5f + float(i) * 0.05f;
    wheel += step(touch, onScreen(0.0f, 0.5f, std::min(v, 1.0f))).wheel;
  }

  CHECK(wheel > 0);
  CHECK(wheel % VrPipBoyTouch::WheelNotch == 0);

  VrPipBoyTouchState state = step(touch, onScreen(0.04f, 0.5f, 1.0f));
  CHECK(!state.button);
  state = step(touch, onScreen(0.04f, 0.5f, 1.0f));
  CHECK(!state.button);
}


TEST_CASE(touch_long_press_is_the_right_button) {
  VrPipBoyTouch touch;
  step(touch, onScreen(0.03f, 0.3f, 0.3f));
  step(touch, onScreen(0.0f, 0.3f, 0.3f));

  uint32_t rightPresses = 0;
  bool released = true;

  for (uint32_t i = 0; i < 90; i++) {
    VrPipBoyTouchState state = step(touch, onScreen(-0.005f, 0.3f, 0.3f));
    CHECK(!state.button);

    if (state.rightButton) {
      CHECK(released);
      CHECK(state.haptic > VrPipBoyTouch::TouchHaptic);
      CHECK(state.aim.kind == VrPipBoyAimKind::Screen);
      rightPresses++;
    }

    released = !state.rightButton;
  }

  CHECK(rightPresses == 1);

  // Lifted after a long press: no click
  VrPipBoyTouchState state = step(touch, onScreen(0.03f, 0.3f, 0.3f));
  CHECK(!state.button);
  state = step(touch, onScreen(0.03f, 0.3f, 0.3f));
  CHECK(!state.button);
}


TEST_CASE(touch_long_press_on_a_location_travels) {
  VrPipBoyTouch touch;
  VrPipBoyTouchPoint point = onMap(0.03f, 0.4f, 0.4f);
  point.marker = true;
  step(touch, point);

  point.distance = 0.0f;
  step(touch, point);

  // Held well past a long press, pushed behind the glass
  point.distance = -0.02f;

  for (uint32_t i = 0; i < 90; i++) {
    VrPipBoyTouchState state = step(touch, point);
    CHECK(!state.rightButton);
    CHECK(!state.button);
  }

  // Lifted: a click where it touched, as a tap
  point.distance = 0.03f;
  VrPipBoyTouchState state = step(touch, point);
  CHECK(state.button);
  CHECK(state.aim.kind == VrPipBoyAimKind::Screen);
}


TEST_CASE(touch_end_tells_what_the_touch_became) {
  // A tap pressed 2 cm behind the glass
  VrPipBoyTouch tap;
  CHECK(!step(tap, onMap(0.03f, 0.4f, 0.4f)).ended.ended);
  CHECK(!step(tap, onMap(0.0f, 0.4f, 0.4f)).ended.ended);
  CHECK(!step(tap, onMap(-0.02f, 0.4f, 0.4f)).ended.ended);

  VrPipBoyTouchEnd end = step(tap, onMap(0.03f, 0.4f, 0.4f)).ended;
  CHECK(end.ended);
  CHECK(end.kind == VrPipBoyTouchEndKind::Tap);
  CHECK(std::abs(end.depth + 0.02f) < 1e-5f);
  CHECK(end.slide < 1e-5f);

  // A touch that slid along the map
  VrPipBoyTouch slide;
  step(slide, onMap(0.03f, 0.4f, 0.4f));
  step(slide, onMap(0.0f, 0.4f, 0.4f));

  VrPipBoyTouchPoint moved = onMap(0.0f, 0.4f, 0.4f);
  moved.plane.x += 0.02f;
  step(slide, moved);

  moved.distance = 0.03f;
  end = step(slide, moved).ended;
  CHECK(end.ended);
  CHECK(end.kind == VrPipBoyTouchEndKind::Slide);
  CHECK(std::abs(end.slide - 0.02f) < 1e-4f);
}


TEST_CASE(touch_long_press_off_locations_places_a_marker) {
  VrPipBoyTouch touch;
  step(touch, onMap(0.03f, 0.4f, 0.4f));
  step(touch, onMap(0.0f, 0.4f, 0.4f));

  uint32_t rightPresses = 0;

  for (uint32_t i = 0; i < 90; i++)
    rightPresses += step(touch, onMap(-0.005f, 0.4f, 0.4f)).rightButton ? 1 : 0;

  CHECK(rightPresses == 1);
}


TEST_CASE(touch_slow_slide_is_no_long_press) {
  VrPipBoyTouch touch;
  step(touch, onScreen(0.03f, 0.5f, 0.5f));
  step(touch, onScreen(0.0f, 0.5f, 0.5f));

  // 1 cm in a second: neither a scroll yet nor a long press
  for (uint32_t i = 1; i <= 90; i++) {
    VrPipBoyTouchState state = step(touch, onScreen(0.0f, 0.5f, 0.5f + float(i) * 0.0017f));
    CHECK(!state.rightButton);
  }
}


TEST_CASE(touch_slide_drags_a_map) {
  VrPipBoyTouch touch;
  step(touch, onMap(0.03f, 0.5f, 0.5f));
  step(touch, onMap(0.0f, 0.5f, 0.5f));

  // Sideways: a list would not scroll, a map is dragged
  bool dragged = false;

  for (uint32_t i = 1; i <= 10; i++) {
    float u = 0.5f + float(i) * 0.03f;
    VrPipBoyTouchState state = step(touch, onMap(0.0f, u, 0.5f));
    CHECK(state.wheel == 0);
    CHECK(state.zoom == 0);
    CHECK(!state.rightButton);

    if (state.dragsMap) {
      CHECK_NEAR(state.aim.surface.x, u, 1e-6);
      dragged = true;
    }
  }

  CHECK(dragged);

  VrPipBoyTouchState state = step(touch, onMap(0.04f, 0.8f, 0.5f));
  CHECK(!state.button);
  CHECK(!state.dragsMap);
}


TEST_CASE(touch_double_tap_slide_zooms_a_map) {
  VrPipBoyTouch touch;
  step(touch, onMap(0.03f, 0.5f, 0.5f));
  step(touch, onMap(0.0f, 0.5f, 0.5f));
  CHECK(step(touch, onMap(0.03f, 0.5f, 0.5f)).button);
  step(touch, onMap(0.03f, 0.5f, 0.5f));

  // Touched again at once, then slid down
  step(touch, onMap(0.0f, 0.5f, 0.5f));
  int32_t zoom = 0;

  for (uint32_t i = 1; i <= 10; i++) {
    VrPipBoyTouchState state = step(touch, onMap(0.0f, 0.5f, 0.5f + float(i) * 0.05f));
    CHECK(state.wheel == 0);
    CHECK(!state.dragsMap);
    zoom += state.zoom;
  }

  CHECK(zoom > 0);
  CHECK(!step(touch, onMap(0.04f, 0.5f, 1.0f)).button);

  // A slide long after a tap drags the map
  for (uint32_t i = 0; i < 60; i++)
    step(touch, onMap(0.04f, 0.5f, 0.5f));

  step(touch, onMap(0.0f, 0.5f, 0.5f));
  bool dragged = false;

  for (uint32_t i = 1; i <= 10; i++)
    dragged |= step(touch, onMap(0.0f, 0.5f, 0.5f + float(i) * 0.05f)).dragsMap;

  CHECK(dragged);
}


TEST_CASE(touch_taps_tab_buttons) {
  VrPipBoyTouch touch;

  VrPipBoyTouchPoint point;
  point.inside = false;
  point.button = 2;
  point.buttonDistance = 0.02f;

  VrPipBoyTouchState state = step(touch, point);
  CHECK(state.aim.kind == VrPipBoyAimKind::Button);
  CHECK(state.aim.button == 2);

  point.buttonDistance = 0.0f;
  state = step(touch, point);
  CHECK(state.haptic > 0.0f);
  CHECK(!state.button);

  point.buttonDistance = 0.03f;
  state = step(touch, point);
  CHECK(state.button);
  CHECK(state.aim.button == 2);

  state = step(touch, point);
  CHECK(!state.button);
}


TEST_CASE(touch_ends_without_pip_boy) {
  VrPipBoyTouch touch;
  step(touch, onScreen(0.03f, 0.5f, 0.5f));
  CHECK(step(touch, onScreen(0.03f, 0.5f, 0.5f)).cursorActive);

  VrPipBoyTouchInput input;
  CHECK(!touch.update(input).cursorActive);
  CHECK(!step(touch, onScreen(0.3f, 0.5f, 0.5f)).cursorActive);
}
