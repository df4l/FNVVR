#include <algorithm>

#include "../../util/log/log.h"

#include "vr_math.h"
#include "vr_terminal_files.h"
#include "vr_terminal_keyboard.h"
#include "vr_text_field_panel.h"

namespace dxvk {

  namespace {

    // Steepest the keyboard tilts back to face the eyes, in radians (45 degrees)
    constexpr float MaxPitch = 0.7853982f;

    // A light tick in the hand that typed a key
    constexpr float   KeyHaptic         = 0.15f;
    constexpr int64_t KeyHapticDuration = 15'000'000;

  }


  VrTextFieldPanel::VrTextFieldPanel(VrPainter& painter, IVRBackend& backend, const VrTexts& texts)
  : m_backend(backend), m_texts(texts), m_panel(painter, backend, VrPanelId::Terminal),
    m_list(VrTerminalImage::Width, VrTerminalImage::Height) {
    m_placement.width  = Width;
    m_placement.height = Width * float(VrTerminalImage::Height) / float(VrTerminalImage::Width);
  }


  bool VrTextFieldPanel::update(const VrPose& head, const VrPointerState& pointer, float dt, std::vector<uint32_t>& keys) {
    if (m_failed)
      return false;

    if (!m_loaded) {
      VrImage keyboard;

      if (!vrLoadTerminalImage(m_texts, m_image, keyboard)) {
        Logger::err("VR: Failed to read the terminal's keyboard and font, the text field has no keyboard");
        m_failed = true;
        return false;
      }

      m_loaded = true;
    }

    if (!m_panel.shown()) {
      place(head);
      m_button    = pointer.button;
      m_pressTime = 0.0f;
      m_view      = VrTerminalKeyboardView();
      m_viewDrawn = false;
    }

    int32_t hovered = pointer.cursorActive ? VrTerminalKeyboard::findKey(pointer.cursor) : -1;

    // A key types when the trigger is pressed on it
    bool pressed = pointer.button && !m_button;
    m_button = pointer.button;

    if (pressed && hovered >= 0) {
      if (uint32_t typed = press(hovered, pointer))
        keys.push_back(typed);
    }

    m_pressTime = std::max(m_pressTime - dt, 0.0f);

    if (m_pressTime <= 0.0f)
      m_view.pressedKey = -1;

    m_view.hoveredKey = hovered;

    if (m_viewDrawn && m_view == m_drawnView && m_panel.shown())
      return true;

    m_list.clear();
    m_image.paint(m_list, m_view, 0.0f, 0.0f, nullptr, false);

    if (!m_panel.paint(m_list) || !m_panel.show(m_placement.pose, Width)) {
      Logger::err("VR: Failed to draw the text field's keyboard");
      m_failed = true;
      hide();
      return false;
    }

    m_drawnView = m_view;
    m_viewDrawn = true;
    return true;
  }


  void VrTextFieldPanel::hide() {
    m_panel.hide();
  }


  void VrTextFieldPanel::place(const VrPose& head) {
    // In front of the eyes, lowered and tilted back to face them as on a
    // desk, below the menu that shows the field
    VrVector3 centre = vrComputePanelPose(head, Distance).position;
    centre.y -= Drop;

    m_placement.pose = vrComputePanelPoseTowards(head, centre, Distance, MaxPitch);
  }


  uint32_t VrTextFieldPanel::press(int32_t index, const VrPointerState& pointer) {
    uint32_t count = 0;
    const VrTerminalKey& key = VrTerminalKeyboard::keys(count)[index];

    uint32_t typed = VrTerminalKeyboard::press(key, m_view.shift, m_view.capsLock);

    if (key.kind == VrTerminalKeyKind::Close)
      typed = VrConsoleKey::Enter;

    m_pressTime = PressTime;
    m_view.pressedKey = index;

    for (uint32_t i = 0; i < VrHandCount; i++) {
      if (pointer.beams[i].active)
        m_backend.applyHaptic(VrHand(i), KeyHaptic, KeyHapticDuration);
    }

    return typed;
  }

}
