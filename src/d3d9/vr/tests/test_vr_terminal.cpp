#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#include "test.h"

#include "../vr_bitmap_font.h"
#include "../vr_dds.h"
#include "../vr_terminal_image.h"
#include "../vr_terminal_keyboard.h"
#include "../vr_terminal_text.h"
#include "../vr_terminal_texture.h"

using namespace dxvk;

namespace {

  int32_t findChar(char c) {
    uint32_t count = 0;
    const VrTerminalKey* keys = VrTerminalKeyboard::keys(count);

    for (uint32_t i = 0; i < count; i++) {
      if (keys[i].kind == VrTerminalKeyKind::Char && keys[i].lower == c)
        return int32_t(i);
    }

    return -1;
  }

  int32_t findLabel(const char* label) {
    uint32_t count = 0;
    const VrTerminalKey* keys = VrTerminalKeyboard::keys(count);

    for (uint32_t i = 0; i < count; i++) {
      if (keys[i].label && !std::strcmp(keys[i].label, label))
        return int32_t(i);
    }

    return -1;
  }

  const VrTerminalKey& keyAt(int32_t index) {
    uint32_t count = 0;
    return VrTerminalKeyboard::keys(count)[index];
  }

  // Centre of a key, as a point of the plate
  VrVector2 keyCentre(int32_t index) {
    const VrTexelRect& plate = VrTerminalKeyboard::Plate;
    const VrTexelRect& rect  = keyAt(index).rect;

    VrVector2 uv;
    uv.x = (0.5f * (rect.left + rect.right) - plate.left) / plate.width();
    uv.y = (0.5f * (rect.top + rect.bottom) - plate.top) / plate.height();
    return uv;
  }

  bool hasBlend(const VrPaintList& list, VrPaintBlend blend) {
    for (const VrPaintBatch& batch : list.batches()) {
      if (batch.blend == blend)
        return true;
    }

    return false;
  }

  // Bounds of the vertices of the batches that draw an image
  void imageBounds(const VrPaintList& list, const VrImage* image, float bounds[4]) {
    bounds[0] = bounds[1] = 1.0e9f;
    bounds[2] = bounds[3] = -1.0e9f;

    for (const VrPaintBatch& batch : list.batches()) {
      if (batch.image != image)
        continue;

      for (uint32_t i = batch.first; i < batch.first + batch.count; i++) {
        const VrPaintVertex& vertex = list.vertices()[i];
        bounds[0] = std::min(bounds[0], vertex.x);
        bounds[1] = std::min(bounds[1], vertex.y);
        bounds[2] = std::max(bounds[2], vertex.x);
        bounds[3] = std::max(bounds[3], vertex.y);
      }
    }
  }

  void put32(std::vector<uint8_t>& data, size_t offset, uint32_t value) {
    std::memcpy(data.data() + offset, &value, sizeof(value));
  }

  void putFloat(std::vector<uint8_t>& data, size_t offset, float value) {
    std::memcpy(data.data() + offset, &value, sizeof(value));
  }

  // A DDS header for a width x height image, without its pixels
  std::vector<uint8_t> ddsHeader(uint32_t width, uint32_t height) {
    std::vector<uint8_t> data(128, 0);
    put32(data, 0, 0x20534444u);
    put32(data, 4, 124);
    put32(data, 12, height);
    put32(data, 16, width);
    put32(data, 76, 32);
    return data;
  }

  std::vector<uint8_t> dxtFile(const char* format, const std::vector<uint8_t>& blocks) {
    std::vector<uint8_t> data = ddsHeader(4, 4);
    put32(data, 80, 0x4);
    std::memcpy(data.data() + 84, format, 4);
    data.insert(data.end(), blocks.begin(), blocks.end());
    return data;
  }

  // A font file: line height 25, one texture, every glyph a box of the
  // given size at the top left of the texture
  std::vector<uint8_t> fontFile(float width, float height) {
    constexpr size_t GlyphsOffset = 8 + 0x120;
    std::vector<uint8_t> data(GlyphsOffset + 256 * 56, 0);
    putFloat(data, 0, 25.0f);
    put32(data, 4, 1);

    for (uint32_t i = 32; i < 127; i++) {
      size_t glyph = GlyphsOffset + i * 56;
      float values[14] = { 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.5f, 0.5f, 0.5f,
        width, height, 1.0f, 2.0f, 18.0f };

      // Capitals are taller than small letters, so that shifting shows
      if (i >= 'a' && i <= 'z')
        values[10] = height / 2.0f;

      std::memcpy(data.data() + glyph, values, sizeof(values));
    }

    // The space has no glyph
    std::memset(data.data() + GlyphsOffset + ' ' * 56, 0, 56);
    putFloat(data, GlyphsOffset + ' ' * 56 + 11 * 4, 17.0f);
    return data;
  }

  // The terminal texture: a light plate whose outermost texels are black
  VrImage terminalTexture() {
    VrImage image;
    image.width  = 512;
    image.height = 512;
    image.pixels.assign(512 * 512, 0xFF000000u);

    const VrTexelRect& plate = VrTerminalKeyboard::Plate;

    for (uint32_t y = uint32_t(plate.top) + 3; y < uint32_t(plate.bottom) - 3; y++) {
      for (uint32_t x = uint32_t(plate.left) + 3; x < uint32_t(plate.right) - 3; x++)
        image.pixels[y * 512 + x] = 0xFF969682u;
    }

    return image;
  }

  VrImage solidGlyphs() {
    VrImage image;
    image.width  = 32;
    image.height = 32;
    image.pixels.assign(32 * 32, 0xFFFFFFFFu);
    return image;
  }

}


TEST_CASE(terminal_keys_lie_on_the_plate_without_overlapping) {
  uint32_t count = 0;
  const VrTerminalKey* keys = VrTerminalKeyboard::keys(count);
  const VrTexelRect& plate = VrTerminalKeyboard::Plate;

  CHECK(count == 63);

  for (uint32_t i = 0; i < count; i++) {
    const VrTexelRect& a = keys[i].rect;
    CHECK(a.left >= plate.left && a.right <= plate.right);
    CHECK(a.top >= plate.top && a.bottom <= plate.bottom);
    CHECK(a.width() > 5.0f && a.height() > 5.0f);

    for (uint32_t j = i + 1; j < count; j++) {
      const VrTexelRect& b = keys[j].rect;
      CHECK(a.right <= b.left || b.right <= a.left || a.bottom <= b.top || b.bottom <= a.top);
    }
  }
}


TEST_CASE(terminal_keyboard_finds_the_key_under_a_point) {
  uint32_t count = 0;
  VrTerminalKeyboard::keys(count);

  for (uint32_t i = 0; i < count; i++)
    CHECK(VrTerminalKeyboard::findKey(keyCentre(int32_t(i))) == int32_t(i));

  // The plate's corners and the light are no key
  CHECK(VrTerminalKeyboard::findKey({ 0.02f, 0.02f }) == -1);
  CHECK(VrTerminalKeyboard::findKey({ 0.98f, 0.98f }) == -1);

  const VrTexelRect& plate = VrTerminalKeyboard::Plate;
  VrVector2 light = { (VrTerminalKeyboard::LightX - plate.left) / plate.width(),
                      (VrTerminalKeyboard::LightY - plate.top)  / plate.height() };
  CHECK(VrTerminalKeyboard::findKey(light) == -1);
}


TEST_CASE(terminal_keyboard_has_the_console_keys) {
  for (const char* label : { "ESC", "EXIT", "PGUP", "PGDN", "BACK", "DEL", "CAPS", "ENTER",
                             "SHIFT", "HOME", "END", "<", ">", "^", "v" })
    CHECK(findLabel(label) >= 0);

  for (char c : std::string("1234567890-=qwertyuiop[]\\asdfghjkl;'zxcvbnm,./ "))
    CHECK(findChar(c) >= 0);

  CHECK(keyAt(findLabel("ESC")).kind  == VrTerminalKeyKind::Close);
  CHECK(keyAt(findLabel("EXIT")).kind == VrTerminalKeyKind::Close);
  CHECK(keyAt(findLabel("CAPS")).kind == VrTerminalKeyKind::CapsLock);
  CHECK(keyAt(findLabel("SHIFT")).kind == VrTerminalKeyKind::Shift);
  CHECK(VrTerminalKeyboard::code(keyAt(findLabel("^")), false) == VrConsoleKey::Up);
  CHECK(VrTerminalKeyboard::code(keyAt(findLabel("v")), false) == VrConsoleKey::Down);
  CHECK(VrTerminalKeyboard::code(keyAt(findLabel("DEL")), false) == VrConsoleKey::Delete);
}


TEST_CASE(terminal_keyboard_never_types_the_console_cursor) {
  uint32_t count = 0;
  const VrTerminalKey* keys = VrTerminalKeyboard::keys(count);

  for (uint32_t i = 0; i < count; i++) {
    if (keys[i].kind != VrTerminalKeyKind::Char)
      continue;

    CHECK(keys[i].lower != '|' && keys[i].upper != '|');
    CHECK(keys[i].lower != '`' && keys[i].upper != '~');
  }
}


TEST_CASE(terminal_keyboard_codes_follow_shift_and_caps_lock) {
  const VrTerminalKey& quote = keyAt(findChar('\''));
  CHECK(VrTerminalKeyboard::code(quote, false) == uint32_t('\''));
  CHECK(VrTerminalKeyboard::code(quote, true)  == uint32_t('"'));

  const VrTerminalKey& q   = keyAt(findChar('q'));
  const VrTerminalKey& one = keyAt(findChar('1'));

  // Caps Lock shifts the letters only, Shift every character, both cancel out
  CHECK( VrTerminalKeyboard::isShifted(q,   false, true));
  CHECK(!VrTerminalKeyboard::isShifted(one, false, true));
  CHECK( VrTerminalKeyboard::isShifted(one, true,  false));
  CHECK(!VrTerminalKeyboard::isShifted(q,   true,  true));
  CHECK(VrTerminalKeyboard::code(one, true) == uint32_t('!'));

  const VrTerminalKey& back = keyAt(findLabel("BACK"));
  CHECK(VrTerminalKeyboard::code(back, false) == VrConsoleKey::Backspace);
  CHECK(VrTerminalKeyboard::code(back, true)  == VrConsoleKey::Backspace);
  CHECK(VrTerminalKeyboard::code(keyAt(findChar(' ')), true) == uint32_t(' '));
}


TEST_CASE(terminal_keyboard_press_releases_shift_after_a_character) {
  bool shift    = false;
  bool capsLock = false;

  uint32_t count = 0;
  const VrTerminalKey* keys = VrTerminalKeyboard::keys(count);
  int32_t shiftKey = -1;
  int32_t capsKey  = -1;
  int32_t closeKey = -1;

  for (uint32_t i = 0; i < count; i++) {
    if (keys[i].kind == VrTerminalKeyKind::Shift && shiftKey < 0)
      shiftKey = int32_t(i);
    if (keys[i].kind == VrTerminalKeyKind::CapsLock)
      capsKey = int32_t(i);
    if (keys[i].kind == VrTerminalKeyKind::Close && closeKey < 0)
      closeKey = int32_t(i);
  }

  CHECK(shiftKey >= 0 && capsKey >= 0 && closeKey >= 0);

  const VrTerminalKey& a = keyAt(findChar('a'));

  CHECK(VrTerminalKeyboard::press(keyAt(shiftKey), shift, capsLock) == 0);
  CHECK(shift);
  CHECK(VrTerminalKeyboard::press(a, shift, capsLock) == uint32_t('A'));
  CHECK(!shift);
  CHECK(VrTerminalKeyboard::press(a, shift, capsLock) == uint32_t('a'));

  CHECK(VrTerminalKeyboard::press(keyAt(capsKey), shift, capsLock) == 0);
  CHECK(capsLock);
  CHECK(VrTerminalKeyboard::press(a, shift, capsLock) == uint32_t('A'));
  CHECK(capsLock);

  CHECK(VrTerminalKeyboard::press(keyAt(findLabel("BACK")), shift, capsLock) == VrConsoleKey::Backspace);
  CHECK(VrTerminalKeyboard::press(keyAt(closeKey), shift, capsLock) == 0);
}


TEST_CASE(dds_decodes_dxt1) {
  // One block: white and black end points; the first pixel takes white,
  // the second black, the third white again, the others the darker of
  // the two colours between them
  std::vector<uint8_t> block = { 0xFF, 0xFF, 0x00, 0x00, 0x04, 0xFF, 0xFF, 0xFF };
  std::vector<uint8_t> file = dxtFile("DXT1", block);

  VrImage image;
  CHECK(vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.width == 4 && image.height == 4);
  CHECK(image.at(0, 0) == 0xFFFFFFFFu);
  CHECK(image.at(1, 0) == 0xFF000000u);
  CHECK(image.at(2, 0) == 0xFFFFFFFFu);
  CHECK(image.at(3, 3) == 0xFF555555u);
}


TEST_CASE(dds_decodes_dxt5_alpha) {
  // Alpha end points 255 and 0, every index 1 (the second end point),
  // then an all-white colour block
  std::vector<uint8_t> block = { 0xFF, 0x00, 0x49, 0x92, 0x24, 0x49, 0x92, 0x24,
                                 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00 };
  std::vector<uint8_t> file = dxtFile("DXT5", block);

  VrImage image;
  CHECK(vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.at(0, 0) == 0x00FFFFFFu);
  CHECK(image.at(3, 2) == 0x00FFFFFFu);
}


TEST_CASE(dds_decodes_a4r4g4b4) {
  std::vector<uint8_t> file = ddsHeader(2, 1);
  put32(file, 80, 0x41);
  put32(file, 88, 16);
  put32(file, 92,  0x0F00);
  put32(file, 96,  0x00F0);
  put32(file, 100, 0x000F);
  put32(file, 104, 0xF000);

  for (uint8_t byte : { uint8_t(0x00), uint8_t(0xF0), uint8_t(0x5F), uint8_t(0x0A) })
    file.push_back(byte);

  VrImage image;
  CHECK(vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.at(0, 0) == 0xFF000000u);
  CHECK(image.at(1, 0) == 0x00AA55FFu);
}


TEST_CASE(dds_decodes_alpha_and_luminance) {
  // A8: alpha only, black
  std::vector<uint8_t> file = ddsHeader(2, 1);
  put32(file, 80, 0x2);
  put32(file, 88, 8);
  put32(file, 104, 0xFF);
  file.push_back(0x00);
  file.push_back(0x80);

  VrImage image;
  CHECK(vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.at(0, 0) == 0x00000000u);
  CHECK(image.at(1, 0) == 0x80000000u);

  // A8L8: the luminance in every colour channel
  file = ddsHeader(1, 1);
  put32(file, 80, 0x20001);
  put32(file, 88, 16);
  put32(file, 92, 0x00FF);
  put32(file, 104, 0xFF00);
  file.push_back(0x40);
  file.push_back(0xC0);

  CHECK(vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.at(0, 0) == 0xC0404040u);
}


TEST_CASE(dds_decodes_the_dx10_extension) {
  // BC1 behind the extension: the same block as the DXT1 test
  std::vector<uint8_t> file = dxtFile("DX10", { });
  std::vector<uint8_t> extension(20, 0);
  put32(extension, 0, 72);
  file.insert(file.end(), extension.begin(), extension.end());

  for (uint8_t byte : { 0xFF, 0xFF, 0x00, 0x00, 0x04, 0xFF, 0xFF, 0xFF })
    file.push_back(byte);

  VrImage image;
  CHECK(vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.at(0, 0) == 0xFFFFFFFFu);
  CHECK(image.at(1, 0) == 0xFF000000u);

  // R8G8B8A8, one pixel
  file = ddsHeader(1, 1);
  put32(file, 80, 0x4);
  std::memcpy(file.data() + 84, "DX10", 4);
  put32(extension, 0, 28);
  file.insert(file.end(), extension.begin(), extension.end());

  for (uint8_t byte : { 0x11, 0x22, 0x33, 0x44 })
    file.push_back(byte);

  CHECK(vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.at(0, 0) == 0x44112233u);

  // BC7 is not read
  put32(file, 128, 98);
  CHECK(!vrDecodeDds(file.data(), file.size(), image));
}


TEST_CASE(dds_decodes_d3dformat_codes) {
  // A8R8G8B8 named by its D3DFORMAT number, no channel masks
  std::vector<uint8_t> file = ddsHeader(1, 1);
  put32(file, 80, 0x4);
  put32(file, 84, 21);

  for (uint8_t byte : { 0x33, 0x22, 0x11, 0x44 })
    file.push_back(byte);

  VrImage image;
  CHECK(vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.at(0, 0) == 0x44112233u);

  // A8L8 by number: the luminance in every colour channel
  file = ddsHeader(1, 1);
  put32(file, 80, 0x4);
  put32(file, 84, 51);
  file.push_back(0x40);
  file.push_back(0xC0);

  CHECK(vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.at(0, 0) == 0xC0404040u);
}


TEST_CASE(dds_decodes_premultiplied_and_unflagged_blocks) {
  // DXT4: the DXT5 alpha block at half alpha, a white colour block that
  // is grey once multiplied by alpha, back to white once divided
  std::vector<uint8_t> block = { 0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                 0x10, 0x84, 0x10, 0x84, 0x00, 0x00, 0x00, 0x00 };
  std::vector<uint8_t> file = dxtFile("DXT4", block);

  VrImage image;
  CHECK(vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.at(0, 0) == 0x80FFFFFFu);

  // DXT1 named without the four-character code's flag
  file = dxtFile("DXT1", { 0xFF, 0xFF, 0x00, 0x00, 0x04, 0xFF, 0xFF, 0xFF });
  put32(file, 80, 0);

  CHECK(vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.at(1, 0) == 0xFF000000u);
}


TEST_CASE(dds_describes_its_header) {
  std::vector<uint8_t> file = dxtFile("ATI2", std::vector<uint8_t>(16, 0));
  std::string text = vrDescribeDds(file.data(), file.size());
  CHECK(text.find("4x4") != std::string::npos);
  CHECK(text.find("'ATI2'") != std::string::npos);

  const uint8_t junk[] = "not a texture";
  CHECK(vrDescribeDds(junk, sizeof(junk)).find("not a DDS") != std::string::npos);
}


TEST_CASE(dds_rejects_other_files) {
  std::vector<uint8_t> file = dxtFile("ATI2", std::vector<uint8_t>(16, 0));
  VrImage image;
  CHECK(!vrDecodeDds(file.data(), file.size(), image));
  CHECK(image.pixels.empty());

  // Too short for its block
  file = dxtFile("DXT1", std::vector<uint8_t>(4, 0));
  CHECK(!vrDecodeDds(file.data(), file.size(), image));

  const uint8_t text[] = "not a texture";
  CHECK(!vrDecodeDds(text, sizeof(text), image));
}


TEST_CASE(bitmap_font_reads_glyph_metrics) {
  std::vector<uint8_t> file = fontFile(14.0f, 20.0f);
  VrBitmapFont font;
  CHECK(font.parse(file.data(), file.size()));
  CHECK_NEAR(font.lineHeight(), 25.0f, 1e-6);

  const VrGlyph& a = font.glyph('A');
  CHECK_NEAR(a.width, 14.0f, 1e-6);
  CHECK_NEAR(a.height, 20.0f, 1e-6);
  CHECK_NEAR(a.advance(), 17.0f, 1e-6);
  CHECK_NEAR(a.u1, 0.5f, 1e-6);
  CHECK_NEAR(a.ascent, 18.0f, 1e-6);

  // A file of another size is not a font of one texture
  file.pop_back();
  CHECK(!font.parse(file.data(), file.size()));
}


TEST_CASE(terminal_image_shows_the_view) {
  std::vector<uint8_t> file = fontFile(14.0f, 20.0f);
  VrBitmapFont font;
  font.parse(file.data(), file.size());

  VrTerminalImage image;
  CHECK(image.initialize(terminalTexture(), font, solidGlyphs(), VrTexts()));

  // The black edge of the plate is transparent, its middle opaque
  const VrImage& plate = image.plate();
  CHECK(plate.width == uint32_t(VrTerminalKeyboard::Plate.width()));
  CHECK((plate.at(0, 0) >> 24) == 0);
  CHECK(plate.at(plate.width / 2, plate.height / 2) == 0xFF969682u);

  VrTerminalKeyboardView view;
  VrPaintList list(VrTerminalImage::Width, VrTerminalImage::Height);
  image.paint(list, view, 0.0f, 0.0f, nullptr, false);

  // The plate fills the image, the names are printed over it
  float bounds[4];
  imageBounds(list, &plate, bounds);
  CHECK(bounds[0] == 0.0f && bounds[1] == 0.0f);
  CHECK(bounds[2] == float(VrTerminalImage::Width) && bounds[3] == float(VrTerminalImage::Height));
  CHECK(list.batches()[0].blend == VrPaintBlend::Over);
  CHECK(hasBlend(list, VrPaintBlend::OverKeepAlpha));
  CHECK(!hasBlend(list, VrPaintBlend::Brighten));
  CHECK(!hasBlend(list, VrPaintBlend::Multiply));
  size_t plain = list.vertices().size();

  // The hovered key is brightened, a pressed key darkened
  list.clear();
  view.hoveredKey = findChar('q');
  image.paint(list, view, 0.0f, 0.0f, nullptr, false);
  CHECK(hasBlend(list, VrPaintBlend::Brighten));
  CHECK(hasBlend(list, VrPaintBlend::Add));

  list.clear();
  view.hoveredKey = -1;
  view.pressedKey = findLabel("ENTER");
  image.paint(list, view, 0.0f, 0.0f, nullptr, false);
  CHECK(hasBlend(list, VrPaintBlend::Multiply));

  // Shift lights the light
  list.clear();
  view.pressedKey = -1;
  view.shift = true;
  image.paint(list, view, 0.0f, 0.0f, nullptr, false);
  CHECK(list.vertices().size() > plain);
}


TEST_CASE(terminal_image_needs_the_whole_plate) {
  VrImage small;
  small.width  = 256;
  small.height = 256;
  small.pixels.assign(256 * 256, 0xFF808080u);

  std::vector<uint8_t> file = fontFile(14.0f, 20.0f);
  VrBitmapFont font;
  font.parse(file.data(), file.size());

  VrTerminalImage image;
  CHECK(!image.initialize(small, font, solidGlyphs(), VrTexts()));

  VrPaintList list(VrTerminalImage::Width, VrTerminalImage::Height);
  image.paint(list, VrTerminalKeyboardView(), 0.0f, 0.0f, nullptr, false);
  CHECK(list.vertices().empty());
}


TEST_CASE(terminal_texture_lays_the_keys_on_the_enlarged_texture) {
  std::vector<uint8_t> file = fontFile(14.0f, 20.0f);
  VrBitmapFont font;
  font.parse(file.data(), file.size());

  VrTerminalImage image;
  CHECK(image.initialize(terminalTexture(), font, solidGlyphs(), VrTexts()));

  VrTerminalTexture copy;
  CHECK(copy.initialize(terminalTexture()));
  CHECK(copy.width()  == 512 * VrTerminalTexture::Scale);
  CHECK(copy.height() == 512 * VrTerminalTexture::Scale);

  VrTerminalKeyboardView view;
  view.hoveredKey = findChar('q');

  VrPaintList list(copy.width(), copy.height());
  copy.paint(list, image, view);

  // First the whole texture, enlarged, replacing what was there
  const VrPaintBatch& base = list.batches()[0];
  CHECK(base.blend == VrPaintBlend::Copy);
  CHECK(base.use == VrPaintImageUse::Picture);
  CHECK(list.vertices()[base.first + 2].x == float(copy.width()));
  CHECK(list.vertices()[base.first + 2].y == float(copy.height()));

  // Then the keyboard on the key tops only, keeping the texture's alpha
  constexpr float Scale = float(VrTerminalTexture::Scale);
  const VrTexelRect& tops = VrTerminalTexture::KeyTops;

  float bounds[4];
  imageBounds(list, &image.plate(), bounds);
  CHECK(bounds[0] == tops.left * Scale && bounds[1] == tops.top * Scale);
  CHECK(bounds[2] == tops.right * Scale && bounds[3] == tops.bottom * Scale);
  CHECK(!hasBlend(list, VrPaintBlend::Over));
  CHECK(hasBlend(list, VrPaintBlend::Brighten));
}


TEST_CASE(terminal_texture_needs_the_whole_plate) {
  VrImage small;
  small.width  = 256;
  small.height = 256;
  small.pixels.assign(256 * 256, 0xFF808080u);

  VrTerminalTexture copy;
  CHECK(!copy.initialize(small));
}


TEST_CASE(terminal_lines_wrap_at_spaces) {
  auto lines = vrWrapTerminalLines({ "abc def ghi" }, 7, 10);
  CHECK(lines.size() == 2);
  CHECK(lines[0] == "abc def");
  CHECK(lines[1] == "ghi");

  // A word longer than a line is cut
  lines = vrWrapTerminalLines({ "abcdefghij" }, 4, 10);
  CHECK(lines.size() == 3);
  CHECK(lines[0] == "abcd");
  CHECK(lines[2] == "ij");

  // Empty lines are kept, line ends dropped, tabs become spaces
  lines = vrWrapTerminalLines({ "", "a\tb\r\n" }, 10, 10);
  CHECK(lines.size() == 2);
  CHECK(lines[0].empty());
  CHECK(lines[1] == "a b");
}


TEST_CASE(terminal_lines_keep_the_last_rows) {
  auto lines = vrWrapTerminalLines({ "one", "two", "three four" }, 5, 3);
  CHECK(lines.size() == 3);
  CHECK(lines[0] == "two");
  CHECK(lines[1] == "three");
  CHECK(lines[2] == "four");
}


TEST_CASE(terminal_command_follows_the_prompt) {
  std::string text;
  uint32_t column = 0;

  vrLayoutTerminalCommand("tgm", 3, 44, text, column);
  CHECK(text == "> tgm");
  CHECK(column == 5);

  vrLayoutTerminalCommand("tgm", 1, 44, text, column);
  CHECK(column == 3);

  // A cursor past the end stands after the last character
  vrLayoutTerminalCommand("tgm", 9, 44, text, column);
  CHECK(column == 5);
}


TEST_CASE(terminal_command_scrolls_to_the_cursor) {
  std::string input(60, 'a');
  input[59] = 'z';

  std::string text;
  uint32_t column = 0;

  vrLayoutTerminalCommand(input, 60, 44, text, column);
  CHECK(text.size() <= 44);
  CHECK(text.substr(0, 2) == "> ");
  CHECK(text.back() == 'z');
  CHECK(column < 44);
  CHECK(column == text.size());

  // At the start, the beginning of the command is shown
  vrLayoutTerminalCommand(input, 0, 44, text, column);
  CHECK(column == 2);
  CHECK(text.back() == 'a');
}
