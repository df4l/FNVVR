#pragma once

#include <string>
#include <vector>

#include "vr_backend.h"
#include "vr_field_keyboard.h"
#include "vr_game_images.h"
#include "vr_menu_pointer.h"
#include "vr_paint_panel.h"
#include "vr_texts.h"

namespace dxvk {

  /**
   * \brief Types in the game's text field with a keyboard of the mod
   *
   * While the field the game asks the player's name with is open, a
   * keyboard drawn in the look of the game's message boxes stands below
   * the menu (VrFieldKeyboard), with the field's question and text. The
   * lasers point at it and the trigger types the key under the laser; the
   * keys go to the game's field as they are typed, so the game checks and
   * enters the name itself. The same keyboard serves every runtime, none
   * of their own keyboards is used. See findings/name-entry.md.
   *
   * Hidden while the console's terminal is shown, which has the input.
   *
   * Only used on the game's main thread.
   */
  class VrTextFieldKeyboard {

  public:

    /// Distance from the eyes to the keyboard, in metres
    constexpr static float Distance  = 0.5f;
    /// Width of the keyboard, in metres
    constexpr static float Width     = 0.6f;
    /// How far below the eyes the keyboard's centre is, in metres
    constexpr static float Drop      = 0.3f;
    /// How long a key is drawn pressed, in seconds
    constexpr static float PressTime = 0.12f;
    /// The text cursor is lit and off for this long each, in seconds
    constexpr static float BlinkTime = 0.5f;

    VrTextFieldKeyboard(VrPainter& painter, IVRBackend& backend, VrGameImages& images, const VrTexts& texts);

    /**
     * \brief Shows the keyboard while the field is open and types its keys
     *
     * \param [in] head Head pose in tracking space, which places the
     *    keyboard when it appears
     * \param [in] pointer What the lasers did on the keyboard
     * \param [in] consoleShown Whether the console's terminal is shown
     * \param [in] dt Duration of a frame in seconds
     */
    void update(const VrPose& head, const VrPointerState& pointer, bool consoleShown, float dt);

    /**
     * \brief Where the keyboard is, for the lasers
     *
     * \returns The keyboard's placement, or \c nullptr while it is hidden
     */
    const VrPanelPlacement* placement() const {
      return m_panel.shown() ? &m_placement : nullptr;
    }

  private:

    IVRBackend&              m_backend;
    VrGameImages&            m_images;

    VrPaintPanel             m_panel;
    VrPaintList              m_list;
    std::vector<std::string> m_labels;
    VrFieldKeyboardView      m_view;
    VrFieldKeyboardView      m_drawnView;
    VrPanelPlacement         m_placement;

    bool  m_failed    = false;
    bool  m_viewDrawn = false;
    bool  m_button    = false;
    bool  m_logged    = false;
    float m_pressTime = 0.0f;
    float m_blinkTime = 0.0f;

    void open(const VrPose& head, const VrPointerState& pointer);

    void press(int32_t index, const VrPointerState& pointer);

    bool draw();

  };

}
