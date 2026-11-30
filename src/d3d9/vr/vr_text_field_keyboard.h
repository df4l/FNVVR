#pragma once

#include "vr_backend.h"
#include "vr_text_entry.h"
#include "vr_text_field_panel.h"

namespace dxvk {

  /**
   * \brief Types in the game's text field with the runtime's keyboard
   *
   * While the field the game asks the player's name with is open, the
   * runtime's own keyboard is shown with the field's question. Its keys are
   * typed in the field as they are pressed, so the field shows the text, and
   * confirming the keyboard enters it. As on a keyboard, the first character
   * replaces the name the field opened with. See VrTextEntry for when the
   * keyboard opens again, and findings/name-entry.md.
   *
   * A runtime without a keyboard (OpenXR) gets the console's keyboard
   * instead, on a panel below the menu, typed with the lasers
   * (VrTextFieldPanel), unless the console itself is shown.
   *
   * Only used on the game's main thread.
   */
  class VrTextFieldKeyboard {

  public:

    VrTextFieldKeyboard(IVRBackend& backend, VrPainter& painter, const VrTexts& texts);

    ~VrTextFieldKeyboard();

    /**
     * \brief Shows, hides or reads the keyboard for a frame
     *
     * \param [in] head Head pose in tracking space, which places the
     *    console's keyboard when it appears
     * \param [in] pointer What the lasers did on the console's keyboard
     * \param [in] consoleShown Whether the console's terminal is shown
     * \param [in] dt Duration of a frame in seconds
     */
    void update(const VrPose& head, const VrPointerState& pointer, bool consoleShown, float dt);

    /**
     * \brief Whether the runtime's keyboard is shown, and has the input
     */
    bool shown() const {
      return m_entry.shown();
    }

    /**
     * \brief Where the console's keyboard is, for the lasers
     *
     * \returns Its placement, or \c nullptr while it is hidden
     */
    const VrPanelPlacement* placement() const {
      return m_panel.placement();
    }

  private:

    void show();

    void type(const std::string& typed, bool confirm);

    void updatePanel(bool open, const VrPose& head, const VrPointerState& pointer, bool consoleShown, float dt);

    IVRBackend&      m_backend;
    VrTextEntry      m_entry;
    VrTextFieldPanel m_panel;
    bool             m_loggedTyping = false;
    bool             m_loggedPanel  = false;

  };

}
