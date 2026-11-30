#pragma once

#include <cstdint>
#include <vector>

#include "vr_backend.h"
#include "vr_menu_pointer.h"
#include "vr_paint_panel.h"
#include "vr_terminal_image.h"

namespace dxvk {

  /**
   * \brief The console's keyboard, typed with the lasers, for a game text field
   *
   * Stands in for the runtime's keyboard where the runtime has none (OpenXR):
   * the keyboard of the world's terminals, flat on its own panel below the
   * menu, its keys named in the terminal font (VrTerminalImage), as the
   * console shows it where there is no stereo view. The trigger types the
   * key a laser points at. The game's text field has no cancel, so EXIT and
   * ESC enter it, as ENTER does; the editing keys the field ignores (page and
   * history keys) do nothing.
   *
   * Only used on the game's main thread.
   */
  class VrTextFieldPanel {

  public:

    /// Distance from the eyes to the keyboard, in metres
    constexpr static float Distance = 0.5f;
    /// Width of the keyboard, in metres
    constexpr static float Width    = 0.55f;
    /// How far below the eyes the keyboard's centre is, in metres
    constexpr static float Drop     = 0.3f;
    /// How long a key is drawn pressed, in seconds
    constexpr static float PressTime = 0.12f;

    VrTextFieldPanel(VrPainter& painter, IVRBackend& backend, const VrTexts& texts);

    /**
     * \brief Where the keyboard is, for the lasers
     *
     * \returns The keyboard's placement, or \c nullptr while it is hidden
     */
    const VrPanelPlacement* placement() const {
      return m_panel.shown() ? &m_placement : nullptr;
    }

    /**
     * \brief Shows the keyboard for a frame and types what the lasers press
     *
     * \param [in] head Head pose in tracking space, which places the
     *    keyboard when it appears
     * \param [in] pointer What the lasers did on the keyboard
     * \param [in] dt Duration of a frame in seconds
     * \param [out] keys Keys typed: characters or VrConsoleKey codes
     * \returns \c false if the keyboard cannot be shown
     */
    bool update(const VrPose& head, const VrPointerState& pointer, float dt, std::vector<uint32_t>& keys);

    /**
     * \brief Hides the keyboard
     */
    void hide();

  private:

    IVRBackend&            m_backend;
    const VrTexts&         m_texts;

    VrPaintPanel           m_panel;
    VrPaintList            m_list;
    VrTerminalImage        m_image;
    VrTerminalKeyboardView m_view;
    VrTerminalKeyboardView m_drawnView;
    VrPanelPlacement       m_placement;

    bool  m_loaded    = false;
    bool  m_failed    = false;
    bool  m_viewDrawn = false;
    bool  m_button    = false;
    float m_pressTime = 0.0f;

    void place(const VrPose& head);

    uint32_t press(int32_t index, const VrPointerState& pointer);

  };

}
