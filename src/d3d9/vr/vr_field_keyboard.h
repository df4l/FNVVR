#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "vr_paint.h"
#include "vr_terminal_keyboard.h"

namespace dxvk {

  /**
   * \brief What the text field's keyboard shows
   */
  struct VrFieldKeyboardView {
    /// Key the active laser points at, -1 if none
    int32_t     hoveredKey  = -1;
    /// Key drawn pressed, -1 if none
    int32_t     pressedKey  = -1;
    bool        shift       = false;
    bool        capsLock    = false;
    /// Whether the text cursor is lit, it blinks
    bool        cursorShown = false;
    /// The field's question and text, in the game's encoding
    std::string title;
    std::string text;

    int32_t otherKey = -1;

    bool operator == (const VrFieldKeyboardView& other) const {
      return otherKey == other.otherKey && hoveredKey == other.hoveredKey && pressedKey == other.pressedKey
          && shift == other.shift && capsLock == other.capsLock
          && cursorShown == other.cursorShown && title == other.title && text == other.text;
    }

    bool operator != (const VrFieldKeyboardView& other) const {
      return !(*this == other);
    }
  };

  /**
   * \brief Layout of the keyboard of the game's text fields
   *
   * A US layout trimmed to what a name needs: digits, letters, the hyphen,
   * the apostrophe, the comma and the full stop, Shift, Caps Lock, Back and
   * Enter, and the space bar. Keys are rectangles in pixels of the
   * keyboard's image, rows centred, as the keys of VrTerminalKeyboard so
   * that they type the same way (VrTerminalKeyboard::press).
   */
  struct VrFieldKeyboard {
    /// Size of the keyboard's image, in pixels
    constexpr static uint32_t Width  = 1280;
    constexpr static uint32_t Height = 600;

    /// All keys, with their count
    static const VrTerminalKey* keys(uint32_t& count);

    /**
     * \brief Finds the key at a point of the image
     *
     * Points in the gaps between keys belong to the nearest key.
     *
     * \param [in] uv Point on the image, (0, 0) top left, (1, 1) bottom right
     * \returns Index of the key, or -1 if the point is on no key
     */
    static int32_t findKey(VrVector2 uv);
  };

  /**
   * \brief Draws the keyboard, in the look of the game's message boxes
   *
   * A black plate framed by the message box's header line and bottom
   * bracket in the HUD's colour, the field's question on the header line,
   * its text under it with a blinking cursor, and the keys outlined. The key
   * the laser points at is framed and filled as the game's buttons under the
   * mouse; a pressed key, Shift and Caps Lock while on, are filled more.
   *
   * \param [out] list Paint list, VrFieldKeyboard::Width by Height
   * \param [in] view What the keyboard shows
   * \param [in] labels Name printed on each key that has one, in the order
   *    of the keys, empty for the others
   * \param [in] colour The HUD's colour
   * \param [in] font The HUD's font, or \c nullptr to draw no text
   */
  void vrPaintFieldKeyboard(VrPaintList& list, const VrFieldKeyboardView& view,
    const std::vector<std::string>& labels, const VrColour& colour, const VrPaintFont* font);

}
