#pragma once

#include "vr_terminal_image.h"

namespace dxvk {

  /**
   * \brief Reads the terminal keyboard's texture and font from the game's archives
   *
   * The keyboard of the world's terminals (terminal01.dds) and the terminal
   * font (font 5), see findings/console.md §7.
   *
   * \param [in] texts The names printed on the keys
   * \param [out] image The keyboard's image, initialized
   * \param [out] keyboard The terminal texture, for the 3D keyboard
   * \returns \c false if a file is missing or cannot be read
   */
  bool vrLoadTerminalImage(const VrTexts& texts, VrTerminalImage& image, VrImage& keyboard);

}
