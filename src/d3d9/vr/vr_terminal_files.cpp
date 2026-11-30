#include "vr_game_addresses.h"
#include "vr_game_file.h"
#include "vr_terminal_files.h"

namespace dxvk {

  namespace {

    constexpr char KeyboardTexture[] = "Data\\Textures\\Terminals\\terminal01.dds";
    constexpr char FontFile[]        = "Data\\Textures\\Fonts\\Fixedsys_Comp_uniform_width.fnt";
    constexpr char FontTexture[]     = "Data\\Textures\\Fonts\\Fixedsys_Comp_uniform_width_0_Lod_A.dds";

    bool readImage(const char* path, VrImage& image) {
      std::vector<uint8_t> data;
      return VrGameFile::read(path, VrGame::ArchiveTextures, data)
          && vrDecodeDds(data.data(), data.size(), image);
    }

  }


  bool vrLoadTerminalImage(const VrTexts& texts, VrTerminalImage& image, VrImage& keyboard) {
    std::vector<uint8_t> font;
    VrBitmapFont metrics;
    VrImage glyphs;

    return VrGameFile::read(FontFile, VrGame::ArchiveTextures, font)
        && metrics.parse(font.data(), font.size())
        && readImage(FontTexture, glyphs)
        && readImage(KeyboardTexture, keyboard)
        && image.initialize(keyboard, metrics, glyphs, texts);
  }

}
