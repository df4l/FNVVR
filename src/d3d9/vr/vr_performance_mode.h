#pragma once

namespace dxvk {

  /**
   * \brief Performance mode of the VR options page
   *
   * Hides the world's decals, as the console's ToggleDecalRendering (TDR)
   * does: the decal meshes placed in the world (road markings, grime on
   * walls) and bullet holes and blood. They are drawn blended after the
   * opaque world, once per eye, and testers on modest hardware found that
   * hiding them gives frames back outdoors (findings/render.md, Decals).
   *
   * While the mode is on, the decals are hidden again each frame, so the
   * console's TDR cannot bring them back. When it is turned off, they are
   * shown again; with the mode off the game's flag is never touched.
   */
  class VrPerformanceMode {

  public:

    /**
     * \brief Checks the game's code the mode relies on
     *
     * \returns \c false if the executable is not the supported version,
     *    in which case the mode does nothing
     */
    bool install();

    /**
     * \brief Turns the mode on or off
     *
     * Takes effect at the next \ref update.
     */
    void setEnabled(bool enabled) {
      m_enabled = enabled;
    }

    /**
     * \brief Applies the mode to the world's accumulator
     *
     * Called once per frame on the game's main thread, before the world is
     * drawn.
     */
    void update();

  private:

    bool m_supported = false;
    bool m_enabled   = false;
    bool m_hidden    = false;

  };

}
