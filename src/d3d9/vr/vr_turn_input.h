#pragma once

namespace dxvk {

  /**
   * \brief How the turning stick turns the player
   *
   * Set by \c d3d9.vrSmoothTurn, \c d3d9.vrSnapTurnAngle and
   * \c d3d9.vrSmoothTurnSpeed in dxvk.conf. Snap turning is the default
   * because it is more comfortable for most people. The player can switch
   * between snap and smooth turning from the VR options page (see
   * \ref VrOptions).
   */
  struct VrTurnConfig {
    /// Turn continuously instead of by steps
    bool  smooth      = false;
    /// Angle of one step, in degrees
    float snapAngle   = 30.0f;
    /// Speed of continuous turning at full deflection, in degrees per second
    float smoothSpeed = 120.0f;
  };

  /**
   * \brief Turns the horizontal deflection of the turning stick into turns
   *
   * A snap turn happens once when the stick is pushed past a threshold, and
   * the stick has to come back near the centre before the next one. Smooth
   * turning scales with the deflection beyond a dead zone.
   */
  class VrTurnInput {

  public:

    /// Deflection that triggers a snap turn
    constexpr static float SnapPress   = 0.7f;
    /// Deflection under which the next snap turn is allowed
    constexpr static float SnapRelease = 0.3f;
    /// Dead zone of smooth turning
    constexpr static float DeadZone    = 0.15f;
    /// Time a stick held over a reset stays near the centre before it
    /// turns again, in seconds
    constexpr static float HeldOverRelease = 0.1f;

    explicit VrTurnInput(const VrTurnConfig& config);

    /**
     * \brief Samples the stick
     *
     * \param [in] stickX Horizontal deflection in [-1, 1], positive right
     * \param [in] dt Time since the previous sample, in seconds
     * \returns Change of heading in radians, positive clockwise (right)
     */
    float update(float stickX, float dt);

    /**
     * \brief Forgets the stick's state, while the stick does not turn
     *
     * Called for example while a menu takes the stick. A stick still held
     * when turning resumes does not turn, by steps or smoothly, until it
     * stayed near the centre for \ref HeldOverRelease: a lock pick twisted
     * with the stick does not turn the player when the lock opens. A
     * single centred sample is not enough, because the first samples read
     * from another set of actions can be centred while the stick is held.
     */
    void reset();

    /**
     * \brief Replaces the configuration, for example from the options page
     *
     * When the mode changes, the stick has to come back near the centre
     * before the next snap turn.
     */
    void setConfig(const VrTurnConfig& config);

  private:

    VrTurnConfig m_config;
    bool         m_armed    = false;
    bool         m_heldOver = false;
    // Time the held over stick has been near the centre, in seconds
    float        m_heldOverCentred = 0.0f;

  };

  /**
   * \brief Horizontal deflection of the stick that turns in a dialogue
   *
   * The stick's vertical scrolls the dialogue's topics: a push mostly
   * sideways turns, any other push counts as a centred stick, so that a
   * snap turn can fire again after it.
   *
   * \param [in] stickX Horizontal deflection in [-1, 1], positive right
   * \param [in] stickY Vertical deflection in [-1, 1], positive up
   * \returns The deflection to pass to VrTurnInput::update
   */
  float vrDialogueTurnStick(float stickX, float stickY);

}
