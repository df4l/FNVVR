#include <algorithm>

#include "vr_field_keyboard.h"

namespace dxvk {

  namespace {

    constexpr float ImageWidth  = float(VrFieldKeyboard::Width);
    constexpr float ImageHeight = float(VrFieldKeyboard::Height);

    // Keys: one unit wide for a character, rows of 13 units at most, centred
    constexpr float Unit      = 84.0f;
    constexpr float KeyGap    = 8.0f;
    constexpr float KeysTop   = 166.0f;
    constexpr float RowPitch  = 76.0f;
    constexpr float KeyHeight = 68.0f;

    // The message box's frame: header line with the question on it and
    // lines fading down from its ends, bottom bracket with lines fading up
    constexpr float FrameLeft   = 40.0f;
    constexpr float FrameRight  = ImageWidth - 40.0f;
    constexpr float HeaderY     = 40.0f;
    constexpr float BottomY     = ImageHeight - 30.0f;
    constexpr float LineWidth   = 3.0f;
    constexpr float FadeLength  = 60.0f;
    constexpr uint32_t FadeSteps = 12;
    constexpr float TitleLeft   = 90.0f;
    constexpr float TitleGap    = 14.0f;

    // The field's text, under the header, and the line it sits on
    constexpr float TextY       = 104.0f;
    constexpr float TextLineY   = 138.0f;
    constexpr float TextMargin  = 180.0f;

    // Height of the capitals, in pixels
    constexpr float TitleCaps   = 22.0f;
    constexpr float TextCaps    = 32.0f;
    constexpr float CharCaps    = 28.0f;
    constexpr float NameCaps    = 19.0f;

    // The game's message boxes: black behind, lines at brightness 200, a
    // button under the mouse filled with the HUD's colour at brightness
    // 128 (menus/globals.xml, menus/prefabs/button_basic.xml), a little
    // more opaque here to read in the headset
    const VrColour Background = { 0.0f, 0.0f, 0.0f, 0.85f };
    constexpr float LineBrightness = 200.0f / 255.0f;
    constexpr float FillBrightness = 0.5f;
    constexpr float IdleOutline    = 0.35f;
    constexpr float HoverFill      = 0.25f;
    constexpr float HeldFill       = 0.45f;
    constexpr float PressedFill    = 0.8f;

    struct KeyRow {
      float       top;
      const char* lower;
      const char* upper;
    };

    VrTexelRect keyRect(float left, float top, float units) {
      return { left, top, left + units * Unit - KeyGap, top + KeyHeight };
    }

    float rowTop(uint32_t row) {
      return KeysTop + float(row) * RowPitch;
    }

    float rowLeft(float units) {
      return 0.5f * (ImageWidth - units * Unit) + 0.5f * KeyGap;
    }

    void addChars(std::vector<VrTerminalKey>& keys, float& x, float top, const char* lower, const char* upper) {
      for (uint32_t i = 0; lower[i]; i++) {
        keys.push_back({ VrTerminalKeyKind::Char, keyRect(x, top, 1.0f), lower[i], upper[i], 0u, nullptr });
        x += Unit;
      }
    }

    void addSpecial(std::vector<VrTerminalKey>& keys, float& x, float top, float units,
        VrTerminalKeyKind kind, uint32_t code, const char* label) {
      keys.push_back({ kind, keyRect(x, top, units), '\0', '\0', code, label });
      x += units * Unit;
    }

    std::vector<VrTerminalKey> buildKeys() {
      std::vector<VrTerminalKey> keys;

      float x = rowLeft(13.0f);
      addChars(keys, x, rowTop(0), "1234567890-", "!@#$%^&*()_");
      addSpecial(keys, x, rowTop(0), 2.0f, VrTerminalKeyKind::Edit, VrConsoleKey::Backspace, "BACK");

      x = rowLeft(11.0f);
      addChars(keys, x, rowTop(1), "qwertyuiop'", "QWERTYUIOP\"");

      x = rowLeft(13.0f);
      addSpecial(keys, x, rowTop(2), 1.5f, VrTerminalKeyKind::CapsLock, 0u, "CAPS");
      addChars(keys, x, rowTop(2), "asdfghjkl", "ASDFGHJKL");
      addSpecial(keys, x, rowTop(2), 2.5f, VrTerminalKeyKind::Edit, VrConsoleKey::Enter, "ENTER");

      x = rowLeft(13.0f);
      addSpecial(keys, x, rowTop(3), 2.0f, VrTerminalKeyKind::Shift, 0u, "SHIFT");
      addChars(keys, x, rowTop(3), "zxcvbnm,.", "ZXCVBNM<>");
      addSpecial(keys, x, rowTop(3), 2.0f, VrTerminalKeyKind::Shift, 0u, "SHIFT");

      x = rowLeft(6.0f);
      keys.push_back({ VrTerminalKeyKind::Char, keyRect(x, rowTop(4), 6.0f), ' ', ' ', 0u, "" });

      return keys;
    }

    const std::vector<VrTerminalKey> g_keys = buildKeys();

    void outline(VrPaintList& list, const VrTexelRect& rect, float width, const VrColour& colour) {
      list.fillRect(rect.left, rect.top, rect.right, rect.top + width, colour);
      list.fillRect(rect.left, rect.bottom - width, rect.right, rect.bottom, colour);
      list.fillRect(rect.left, rect.top + width, rect.left + width, rect.bottom - width, colour);
      list.fillRect(rect.right - width, rect.top + width, rect.right, rect.bottom - width, colour);
    }

    // A vertical line fading out from y0 towards y1
    void fadeLine(VrPaintList& list, float x, float y0, float y1, const VrColour& colour) {
      float step = (y1 - y0) / float(FadeSteps);

      for (uint32_t i = 0; i < FadeSteps; i++) {
        float a = y0 + float(i) * step;
        float b = a + step;
        list.fillRect(x, std::min(a, b), x + LineWidth, std::max(a, b),
          colour.faded(1.0f - (float(i) + 0.5f) / float(FadeSteps)));
      }
    }

    float capsScale(const VrPaintFont& font, float caps) {
      float ascent = font.metrics.glyph('A').ascent;
      return ascent > 0.0f ? caps / ascent : 1.0f;
    }

    VrColour scaled(const VrColour& colour, float brightness, float alpha) {
      return { colour.r * brightness, colour.g * brightness, colour.b * brightness, colour.a * alpha };
    }

    void paintFrame(VrPaintList& list, const VrFieldKeyboardView& view, const VrColour& line, const VrPaintFont* font) {
      float half = 0.5f * LineWidth;
      float titleRight = TitleLeft;

      if (font && !view.title.empty()) {
        float scale = capsScale(*font, TitleCaps);
        float width = std::min(VrPaintList::measureText(*font, view.title, scale), FrameRight - TitleLeft - 2.0f * TitleGap);
        list.drawTextBlock(*font, view.title, TitleLeft + 0.5f * width, HeaderY, width, scale, 0.5f * scale, 1, line);
        titleRight = TitleLeft + width;
      }

      if (titleRight > TitleLeft) {
        list.fillRect(FrameLeft, HeaderY - half, TitleLeft - TitleGap, HeaderY + half, line);
        list.fillRect(titleRight + TitleGap, HeaderY - half, FrameRight, HeaderY + half, line);
      } else {
        list.fillRect(FrameLeft, HeaderY - half, FrameRight, HeaderY + half, line);
      }

      fadeLine(list, FrameLeft, HeaderY - half, HeaderY + FadeLength, line);
      fadeLine(list, FrameRight - LineWidth, HeaderY - half, HeaderY + FadeLength, line);

      list.fillRect(FrameLeft, BottomY - half, FrameRight, BottomY + half, line);
      fadeLine(list, FrameLeft, BottomY + half, BottomY - FadeLength, line);
      fadeLine(list, FrameRight - LineWidth, BottomY + half, BottomY - FadeLength, line);
    }

    void paintText(VrPaintList& list, const VrFieldKeyboardView& view, const VrColour& colour,
        const VrColour& line, const VrPaintFont* font) {
      list.fillRect(TextMargin, TextLineY, ImageWidth - TextMargin, TextLineY + 2.0f, line.faded(IdleOutline));

      if (!font)
        return;

      // The cursor's place is kept while it is off, so that the text does
      // not move as it blinks
      float scale = capsScale(*font, TextCaps);
      float textWidth   = VrPaintList::measureText(*font, view.text, scale);
      float cursorWidth = VrPaintList::measureText(*font, "_", scale);
      float left = 0.5f * (ImageWidth - textWidth - cursorWidth);
      float baseline = TextY + 0.5f * TextCaps;

      list.drawText(*font, view.text, left, baseline, scale, colour);

      if (view.cursorShown)
        list.drawText(*font, "_", left + textWidth, baseline, scale, colour);
    }

  }


  const VrTerminalKey* VrFieldKeyboard::keys(uint32_t& count) {
    count = uint32_t(g_keys.size());
    return g_keys.data();
  }


  int32_t VrFieldKeyboard::findKey(VrVector2 uv) {
    float x = uv.x * ImageWidth;
    float y = uv.y * ImageHeight;
    float margin = 0.5f * KeyGap;

    for (size_t i = 0; i < g_keys.size(); i++) {
      const VrTexelRect& rect = g_keys[i].rect;

      if (x >= rect.left - margin && x <= rect.right + margin
       && y >= rect.top - margin && y <= rect.bottom + margin)
        return int32_t(i);
    }

    return -1;
  }


  void vrPaintFieldKeyboard(VrPaintList& list, const VrFieldKeyboardView& view,
      const std::vector<std::string>& labels, const VrColour& colour, const VrPaintFont* font) {
    VrColour line = scaled(colour, LineBrightness, 1.0f);

    list.clear();
    list.setBlend(VrPaintBlend::Over);
    list.fillRect(0.0f, 0.0f, ImageWidth, ImageHeight, Background);

    paintFrame(list, view, line, font);
    paintText(list, view, colour, line, font);

    for (size_t i = 0; i < g_keys.size(); i++) {
      const VrTerminalKey& key = g_keys[i];

      bool held = (key.kind == VrTerminalKeyKind::Shift && view.shift)
               || (key.kind == VrTerminalKeyKind::CapsLock && view.capsLock);
      bool hovered = int32_t(i) == view.hoveredKey || int32_t(i) == view.otherKey;
      bool pressed = int32_t(i) == view.pressedKey;

      float fill = pressed ? PressedFill : held ? HeldFill : hovered ? HoverFill : 0.0f;

      if (fill > 0.0f)
        list.fillRect(key.rect.left, key.rect.top, key.rect.right, key.rect.bottom, scaled(colour, FillBrightness, fill));

      bool lit = hovered || pressed || held;
      outline(list, key.rect, lit ? LineWidth : 2.0f, lit ? line : line.faded(IdleOutline));

      if (!font)
        continue;

      char character[2] = { VrTerminalKeyboard::isShifted(key, view.shift, view.capsLock) ? key.upper : key.lower, '\0' };
      const std::string text = key.label ? (i < labels.size() ? labels[i] : std::string(key.label)) : std::string(character);

      if (text.empty() || text == " ")
        continue;

      float caps  = text.size() > 1 ? NameCaps : CharCaps;
      float scale = capsScale(*font, caps);
      float cx = 0.5f * (key.rect.left + key.rect.right);
      float cy = 0.5f * (key.rect.top + key.rect.bottom);

      list.drawTextBlock(*font, text, cx, cy, key.rect.width() - 2.0f * KeyGap, scale, 0.5f * scale, 1, colour);
    }
  }

}
