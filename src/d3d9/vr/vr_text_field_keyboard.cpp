#include <algorithm>
#include <cmath>

#include "../../util/log/log.h"

#include "vr_game_text_edit.h"
#include "vr_math.h"
#include "vr_text_field_keyboard.h"

namespace dxvk {

  namespace {

    // Steepest the keyboard tilts back to face the eyes, in radians (45 degrees)
    constexpr float MaxPitch = 0.7853982f;

    // A light tick in the hand that typed a key
    constexpr float   KeyHaptic         = 0.15f;
    constexpr int64_t KeyHapticDuration = 15'000'000;

  }


  VrTextFieldKeyboard::VrTextFieldKeyboard(VrPainter& painter, IVRBackend& backend, VrGameImages& images, const VrTexts& texts)
  : m_backend(backend), m_images(images), m_panel(painter, backend, VrPanelId::Terminal),
    m_list(VrFieldKeyboard::Width, VrFieldKeyboard::Height) {
    m_placement.width  = Width;
    m_placement.height = Width * float(VrFieldKeyboard::Height) / float(VrFieldKeyboard::Width);

    uint32_t count = 0;
    const VrTerminalKey* keys = VrFieldKeyboard::keys(count);
    m_labels.resize(count);

    for (uint32_t i = 0; i < count; i++) {
      if (keys[i].label && keys[i].label[0])
        m_labels[i] = texts.text((std::string("key.") + keys[i].label).c_str(), keys[i].label);
    }
  }


  void VrTextFieldKeyboard::update(const VrPose& head, const VrPointerState& pointer, bool consoleShown, float dt) {
    if (m_failed || consoleShown || !VrGameTextEdit::isOpen()) {
      m_panel.hide();
      return;
    }

    if (!m_panel.shown())
      open(head, pointer);

    int32_t hovered = pointer.cursorActive ? VrFieldKeyboard::findKey(pointer.cursor) : -1;

    // A key types when the trigger is pressed on it
    bool pressed = pointer.button && !m_button;
    m_button = pointer.button;

    if (pressed && hovered >= 0)
      press(hovered, pointer);

    m_blinkTime += dt;
    m_pressTime  = std::max(m_pressTime - dt, 0.0f);

    if (m_pressTime <= 0.0f)
      m_view.pressedKey = -1;

    m_view.otherKey=-1;
    for (unsigned i=0;i<VrHandCount;++i)
      if (pointer.panelHits[i].hit && !pointer.beams[i].active)
        m_view.otherKey=VrFieldKeyboard::findKey(pointer.panelHits[i].uv);
    m_view.hoveredKey  = hovered;
    m_view.cursorShown = std::fmod(m_blinkTime, 2.0f * BlinkTime) < BlinkTime;
    VrGameTextEdit::read(m_view.title, m_view.text);

    if (!draw()) {
      Logger::err("VR: Failed to draw the text field's keyboard, the field cannot be typed in");
      m_failed = true;
      m_panel.hide();
    }
  }


  void VrTextFieldKeyboard::open(const VrPose& head, const VrPointerState& pointer) {
    // In front of the eyes, lowered and tilted back to face them as on a
    // desk, below the menu that shows the field
    VrVector3 centre = vrComputePanelPose(head, Distance).position;
    centre.y -= Drop;

    m_placement.pose = vrComputePanelPoseTowards(head, centre, Distance, MaxPitch);
    m_button    = pointer.button;
    m_pressTime = 0.0f;
    m_blinkTime = 0.0f;
    m_view      = VrFieldKeyboardView();
    m_viewDrawn = false;

    if (!m_logged) {
      Logger::info("VR: The mod's keyboard is shown for the game's text field");
      m_logged = true;
    }
  }


  void VrTextFieldKeyboard::press(int32_t index, const VrPointerState& pointer) {
    uint32_t count = 0;
    const VrTerminalKey& key = VrFieldKeyboard::keys(count)[index];

    if (uint32_t typed = VrTerminalKeyboard::press(key, m_view.shift, m_view.capsLock))
      VrGameTextEdit::pressKeys({ typed });

    // The cursor stays lit while typing
    m_blinkTime = 0.0f;
    m_pressTime = PressTime;
    m_view.pressedKey = index;

    for (uint32_t i = 0; i < VrHandCount; i++) {
      if (pointer.beams[i].active)
        m_backend.applyHaptic(VrHand(i), KeyHaptic, KeyHapticDuration);
    }
  }


  bool VrTextFieldKeyboard::draw() {
    if (m_viewDrawn && m_view == m_drawnView && m_panel.shown())
      return true;

    if (!m_viewDrawn || m_view != m_drawnView) {
      vrPaintFieldKeyboard(m_list, m_view, m_labels, VrGameImages::hudColour(), m_images.font());

      if (!m_panel.paint(m_list))
        return false;

      m_drawnView = m_view;
      m_viewDrawn = true;
    }

    return m_panel.show(m_placement.pose, Width);
  }

}
