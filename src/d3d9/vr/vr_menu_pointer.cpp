#include <algorithm>
#include <cmath>

#include "vr_math.h"
#include "vr_menu_pointer.h"

namespace dxvk {

  VrPanelHit vrIntersectPanel(const VrPose& ray, const VrPanelPlacement& panel) {
    VrPanelHit result;

    if (panel.width <= 0.0f || panel.height <= 0.0f)
      return result;

    // In the panel's frame the panel lies in the plane z = 0 and faces +Z
    VrPose toPanel = vrInverse(panel.pose);
    VrVector3 origin    = vrTransformPoint(toPanel, ray.position);
    VrVector3 direction = vrRotate(toPanel.orientation,
      vrRotate(ray.orientation, VrVector3 { 0.0f, 0.0f, -1.0f }));

    // Only from the front, towards the panel
    if (origin.z <= 0.0f || direction.z >= 0.0f)
      return result;

    float distance = -origin.z / direction.z;
    VrVector3 point = origin + direction * distance;

    float u = point.x / panel.width + 0.5f;
    float v = 0.5f - point.y / panel.height;

    if (u < 0.0f || u > 1.0f || v < 0.0f || v > 1.0f)
      return result;

    result.hit      = true;
    result.uv       = { u, v };
    result.distance = distance;
    return result;
  }


  VrPointerState VrMenuPointer::update(const VrPointerInput& input) {
    VrPointerState state;

    std::array<VrPanelHit, VrHandCount> hits;
    std::array<VrPanelHit, VrHandCount> surfaceHits;
    std::array<bool, VrHandCount> pressed = { };

    for (uint32_t i = 0; i < VrHandCount; i++) {
      const VrControllerState& controller = input.controllers[i];

      if (input.panel && controller.isActive)
        hits[i] = vrIntersectPanel(controller.aimPose, *input.panel);

      if (input.surface && controller.isActive && !hits[i].hit)
        surfaceHits[i] = vrIntersectPanel(controller.aimPose, *input.surface);

      pressed[i] = input.triggers[i] && !m_triggers[i];
      m_triggers[i] = input.triggers[i];
    }

    // One game mouse. Do not let a second press steal a pending release.
    bool capture = input.panel && (input.dialogue || input.panelClicks);
    state.panelHits = hits;
    if (capture) m_padTriggers = {};
    bool pending = m_click != Click::Idle;
    bool cancelled = pending && (!capture || input.padUsed || !hits[uint32_t(m_hand)].hit ||
        m_clickMenu!=input.menuToken || m_clickDialogue!=input.dialogue);
    if (!pending) {
      for (uint32_t i = 0; i < VrHandCount; i++) {
        if (pressed[i] && (hits[i].hit || surfaceHits[i].hit))
          m_hand = VrHand(i);
      }
    }

    uint32_t other = 1u - uint32_t(m_hand);

    // A press on a world-space table takes precedence over an idle
    // laser pointing at the UI panel with the opposite hand.
    if (!hits[uint32_t(m_hand)].hit && hits[other].hit &&
        !(surfaceHits[uint32_t(m_hand)].hit && input.triggers[uint32_t(m_hand)]))
      m_hand = VrHand(other);
    else if (!hits[uint32_t(m_hand)].hit && !surfaceHits[uint32_t(m_hand)].hit && surfaceHits[other].hit)
      m_hand = VrHand(other);

    const VrPanelHit& hit = hits[uint32_t(m_hand)];

    // A press on the panel away from anything to click is the gamepad's
    // trigger until it is released; the surface keeps its own triggers
    bool padTrigger = false;

    for (uint32_t i = 0; i < VrHandCount; i++) {
      if (!input.triggers[i])
        m_padTriggers[i] = false;
      else if (pressed[i] && hits[i].hit && !capture && !input.overTarget)
        m_padTriggers[i] = true;

      padTrigger |= m_padTriggers[i];
    }

    if (!hit.hit || cancelled) {
      m_cursorActive = false;
      m_hasAnchor    = false;
    } else if (input.padUsed || padTrigger) {
      // The laser has to move away from here to take the menus back
      m_cursorActive = false;
      m_hasAnchor    = true;
      m_anchor       = hit.uv;
    } else if (!m_cursorActive) {
      float moved = std::hypot(hit.uv.x - m_anchor.x, hit.uv.y - m_anchor.y);
      m_cursorActive = !m_hasAnchor || moved >= MoveThreshold || pressed[uint32_t(m_hand)];
    }

    for (uint32_t i = 0; i < VrHandCount; i++) {
      const VrPanelHit& beamHit = hits[i].hit ? hits[i] : surfaceHits[i];
      state.beams[i].visible = beamHit.hit;
      state.beams[i].length  = beamHit.distance;
      state.beams[i].active  = VrHand(i) == m_hand && (m_cursorActive || surfaceHits[i].hit);
    }

    const VrPanelHit& surfaceHit = surfaceHits[uint32_t(m_hand)];

    if (surfaceHit.hit) {
      state.surface.hit     = true;
      state.surface.uv      = surfaceHit.uv;
      state.surface.trigger = input.triggers[uint32_t(m_hand)];
      state.surface.hand    = m_hand;
    }

    if (cancelled) {
      state.panelHits = {};
      state.surface = {};
      m_click = Click::Idle;
    }

    state.cursorActive  = m_cursorActive;
    state.triggersTaken = cancelled || m_cursorActive || (state.surface.hit && !input.surfaceKeepsTriggers);

    if (m_cursorActive) {
      state.cursor = hit.uv;
      const uint32_t owner = uint32_t(m_hand);
      state.button = input.triggers[owner];
      if (capture) {
        // The interface picks the tile at the last mouse position and
        // selects on release. Aim for one poll, then send down and up at
        // the captured point, even when the trigger was tapped briefly.
        if (!pending && pressed[owner]) {
          m_clickMenu=input.menuToken;
          m_clickDialogue=input.dialogue;
          m_pressPoint = hit.uv;
          m_click = Click::Aim;
        }
        state.button = pending && (m_click == Click::Aim || input.triggers[owner]);
        if (pending) {
          // Hold a reply still, but allow dragging sliders in other menus.
          if (!input.dialogue && m_click==Click::Down && input.triggers[owner])
            m_pressPoint=hit.uv;
          state.cursor = m_pressPoint;
          state.panelHits[owner].uv=m_pressPoint;
          m_click = state.button ? Click::Down : Click::Idle;
        }
      }
      state.wheel  = updateWheel(input.wheel, input.dt);
    } else {
      m_wheelTimer = 0.0f;
    }

    return state;
  }


  int32_t VrMenuPointer::updateWheel(float stick, float dt) {
    if (std::abs(stick) < WheelThreshold) {
      m_wheelTimer = 0.0f;
      return 0;
    }

    // One notch at once, then one per repeat time while the stick is held
    m_wheelTimer -= dt;

    if (m_wheelTimer > 0.0f)
      return 0;

    m_wheelTimer = WheelRepeatTime;
    return stick > 0.0f ? WheelNotch : -WheelNotch;
  }

}
