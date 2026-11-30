#include <cstring>

#include "test.h"

#include "../vr_field_keyboard.h"

using namespace dxvk;

namespace {

  int32_t findChar(char c) {
    uint32_t count = 0;
    const VrTerminalKey* keys = VrFieldKeyboard::keys(count);

    for (uint32_t i = 0; i < count; i++) {
      if (keys[i].kind == VrTerminalKeyKind::Char && keys[i].lower == c)
        return int32_t(i);
    }

    return -1;
  }

  int32_t findLabel(const char* label) {
    uint32_t count = 0;
    const VrTerminalKey* keys = VrFieldKeyboard::keys(count);

    for (uint32_t i = 0; i < count; i++) {
      if (keys[i].label && !std::strcmp(keys[i].label, label))
        return int32_t(i);
    }

    return -1;
  }

  VrVector2 centreOf(int32_t index) {
    uint32_t count = 0;
    const VrTexelRect& rect = VrFieldKeyboard::keys(count)[index].rect;
    return { 0.5f * (rect.left + rect.right) / float(VrFieldKeyboard::Width),
             0.5f * (rect.top + rect.bottom) / float(VrFieldKeyboard::Height) };
  }

}


TEST_CASE(field_keys_lie_in_the_image_without_overlapping) {
  uint32_t count = 0;
  const VrTerminalKey* keys = VrFieldKeyboard::keys(count);
  CHECK(count > 40);

  for (uint32_t i = 0; i < count; i++) {
    const VrTexelRect& a = keys[i].rect;
    CHECK(a.left >= 0.0f && a.top >= 0.0f);
    CHECK(a.right <= float(VrFieldKeyboard::Width) && a.bottom <= float(VrFieldKeyboard::Height));
    CHECK(a.width() > 0.0f && a.height() > 0.0f);

    for (uint32_t j = i + 1; j < count; j++) {
      const VrTexelRect& b = keys[j].rect;
      CHECK(a.right <= b.left || b.right <= a.left || a.bottom <= b.top || b.bottom <= a.top);
    }
  }
}


TEST_CASE(field_keyboard_finds_the_key_under_a_point) {
  uint32_t count = 0;
  VrFieldKeyboard::keys(count);

  for (int32_t i = 0; i < int32_t(count); i++)
    CHECK(VrFieldKeyboard::findKey(centreOf(i)) == i);

  // The corners of the image are on the frame, not on a key
  CHECK(VrFieldKeyboard::findKey({ 0.01f, 0.01f }) == -1);
  CHECK(VrFieldKeyboard::findKey({ 0.99f, 0.99f }) == -1);
}


TEST_CASE(field_keyboard_types_a_name) {
  CHECK(findLabel("BACK") >= 0);
  CHECK(findLabel("ENTER") >= 0);
  CHECK(findLabel("SHIFT") >= 0);
  CHECK(findLabel("CAPS") >= 0);

  uint32_t count = 0;
  const VrTerminalKey* keys = VrFieldKeyboard::keys(count);

  for (char c : std::string("abcdefghijklmnopqrstuvwxyz0123456789-'., "))
    CHECK(findChar(c) >= 0);

  bool shift = false;
  bool capsLock = false;
  CHECK(VrTerminalKeyboard::press(keys[findLabel("SHIFT")], shift, capsLock) == 0);
  CHECK(VrTerminalKeyboard::press(keys[findChar('j')], shift, capsLock) == uint32_t('J'));
  CHECK(VrTerminalKeyboard::press(keys[findChar('j')], shift, capsLock) == uint32_t('j'));
  CHECK(VrTerminalKeyboard::press(keys[findLabel("BACK")], shift, capsLock) == VrConsoleKey::Backspace);
  CHECK(VrTerminalKeyboard::press(keys[findLabel("ENTER")], shift, capsLock) == VrConsoleKey::Enter);
}


TEST_CASE(field_keyboard_never_types_what_the_game_refuses) {
  // The name's validator refuses \ and ~, and the game's text fields draw |
  // as their cursor
  uint32_t count = 0;
  const VrTerminalKey* keys = VrFieldKeyboard::keys(count);

  for (uint32_t i = 0; i < count; i++) {
    for (char c : { keys[i].lower, keys[i].upper })
      CHECK(c != '\\' && c != '~' && c != '|');
  }
}


TEST_CASE(field_keyboard_paints_without_a_font) {
  VrPaintList list(VrFieldKeyboard::Width, VrFieldKeyboard::Height);
  VrFieldKeyboardView view;
  view.hoveredKey = findChar('a');
  view.shift = true;

  vrPaintFieldKeyboard(list, view, {}, { 1.0f, 0.7f, 0.25f, 1.0f }, nullptr);
  CHECK(!list.vertices().empty());
}
