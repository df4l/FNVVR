#pragma once

#include <memory>

#include "../d3d9_include.h"

#include "vr_backend.h"
#include "vr_game_resolution.h"
#include "vr_options.h"
#include "vr_stereo_renderer.h"
#include "vr_tutorials.h"

namespace dxvk {

  class VrExtensionProvider;

  /**
   * \brief Process-wide owner of the active VR backend
   *
   * The backend has to exist before the Vulkan instance is created,
   * because it decides which Vulkan extensions are enabled. For that reason
   * this object is created once per process, before the first D3D9
   * interface, and lives until the process ends.
   *
   * The backend is chosen by the \c d3d9.vrBackend option in dxvk.conf, which
   * the \c DXVK_VR_BACKEND environment variable overrides. Valid values are
   * "off" (default), "emulator", "openvr" and "openxr".
   */
  class VrSystem {

  public:

    ~VrSystem();

    /**
     * \brief Creates the VR system if VR is enabled
     *
     * Registers the Vulkan extension provider. Must be called before
     * the first Vulkan instance is created. Calling it again has no effect.
     */
    static void initialize();

    /**
     * \brief Called after a D3D9 interface was created
     *
     * The VR runtime is running from then on, so the headset's resolution
     * is known. The first call makes the game render at a resolution chosen
     * for the headset, unless \c d3d9.vrHeadsetResolution is off. Safe to
     * call when VR is disabled.
     */
    static void onInterfaceCreated();

    /**
     * \brief Returns the VR system, or \c nullptr when VR is disabled
     */
    static VrSystem* get();

    /**
     * \brief Called by a swap chain before it presents
     *
     * Hands the frame to the VR layer, see VrStereoRenderer::onPresent.
     * Safe to call when VR is disabled.
     *
     * \param [in] swapchain Swap chain being presented
     * \returns What the swap chain does with the present: the first eye's
     *    frame is dropped, and a frame paced by the runtime does not wait
     *    for the desktop display
     */
    static VrPresentMode onPresent(IDirect3DSwapChain9* swapchain);

    IVRBackend& backend() { return *m_backend; }

    /**
     * \brief Starts the VR session on the device's Vulkan queue
     *
     * Also hooks the game's rendering so that it draws both eyes,
     * if the executable is the supported version.
     *
     * \param [in] device D3D9 device created by DXVK
     * \returns \c true if the session is running
     */
    bool attachDevice(IDirect3DDevice9* device);

    /**
     * \brief Ends the session
     */
    void detachDevice();

    bool hasSession() const { return m_hasSession; }

  private:

    VrSystem(std::unique_ptr<IVRBackend> backend, bool showPreview,
      const VrPanelConfig& panel, const VrTurnConfig& turn, bool weaponInHand, bool headsetResolution,
      const VrGameTimerConfig& timer, const VrRenderPassConfig& passes, const VrDeveloperConfig& developer,
      const VrSwingConfig& swing);

    std::unique_ptr<IVRBackend>          m_backend;
    std::unique_ptr<VrExtensionProvider> m_extensionProvider;
    VrTexts                              m_texts;
    std::unique_ptr<VrStereoRenderer>    m_stereoRenderer;
    bool                                 m_showPreview;
    VrPanelConfig                        m_panelConfig;
    VrTurnConfig                         m_turnConfig;
    float                                m_pipBoyScale = 1.0f;
    float                                m_pipBoyAngle = 0.0f;
    bool                                 m_pipBoyTouch = true;
    bool                                 m_immersiveMinigames = true;
    bool                                 m_manualReload = true;
    float                                m_revolverFlickAngle = VrFlickReach().angle;
    bool                                 m_scopes = true;
    bool                                 m_roomscale = false;
    bool                                 m_foveation = false;
    VrGraphics m_graphics;
    bool                                 m_hideDecals = false;
    bool                                 m_handPush = true;
    VrNpcHandling                        m_npcHandling;
    bool                                 m_asyncHandOff = true;
    bool                                 m_asyncSubmit  = false;
    bool                                 m_occlusionCulling = true;
    VrSneakConfig                        m_sneakConfig;
    bool                                 m_weaponInHand;
    VrGameTimerConfig                    m_timerConfig;
    VrRenderPassConfig                   m_passConfig;
    VrDeveloperConfig                    m_developerConfig;
    VrSwingConfig                        m_swingConfig;
    VrGameResolution                     m_resolution;
    bool                                 m_headsetResolution;
    bool                                 m_resolutionChosen = false;
    // The game renders at the eye's aspect instead of 4:3 at least
    bool                                 m_eyeAspect = true;
    bool                                 m_forceGameSettings = false;
    bool                                 m_rewriteTutorials = false;
    std::unique_ptr<VrTutorials>         m_tutorials;
    bool                                 m_hideGameWindow = false;
    bool                                 m_keepGameActive = false;
    bool                                 m_hasSession = false;

    void chooseResolution();

    void applyOptions(const VrOptions& options);

  };

}
