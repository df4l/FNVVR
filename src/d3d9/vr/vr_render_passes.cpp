#include <iomanip>
#include <sstream>
#include <string>

#include "../../util/log/log.h"
#include "../../util/util_string.h"

#include "vr_game_addresses.h"
#include "vr_game_memory.h"
#include "vr_render_passes.h"
#include "vr_occlusion_culling.h"

namespace dxvk {

  namespace {

    using ClearFn = void (__fastcall*)(void* renderer, void* unused, const void* rect, uint32_t flags);
    using PassFn  = uintptr_t (__fastcall*)(void* main, void* unused);
    using Pass4Fn = uintptr_t (__fastcall*)(void* main, void* unused,
      uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d);
    using EnableScissorFn  = void (__cdecl*)(int32_t left, int32_t top, int32_t right, int32_t bottom);
    using DisableScissorFn = void (__cdecl*)();

    // Stereo frames covered by each logged window
    constexpr uint32_t WindowFrames = 900;

    VrRenderPasses* g_renderPasses = nullptr;
    uintptr_t g_opaque = VrGame::RenderScenePreResolveDepth;

    // The function the first-person depth clear called: the game's, or
    // another mod's hook
    uintptr_t g_clearBuffer = VrGame::RendererClearBuffer;

    template<typename Fn>
    Fn game(uintptr_t address) {
      return reinterpret_cast<Fn>(address);
    }

    std::string fixed(double value) {
      std::ostringstream stream;
      stream << std::fixed << std::setprecision(2) << value;
      return stream.str();
    }

    bool redirect(uintptr_t site, uintptr_t target, const void* hook, const char* name) {
      if (VrGameMemory::redirectCall(site, target, hook))
        return true;

      Logger::info(str::format("VR: The ", name, " call of the world render was not found, it is not timed per eye"));
      return false;
    }


  }


  VrRenderPasses::VrRenderPasses(const VrRenderPassConfig& config)
  : m_config(config), m_profile(WindowFrames) { }


  VrRenderPasses::~VrRenderPasses() {
    // The redirected calls stay in place and fall through to the game's functions
    g_renderPasses = nullptr;
  }


  std::unique_ptr<VrRenderPasses> VrRenderPasses::install(const VrRenderPassConfig& config) {
    if (g_renderPasses)
      return nullptr;

    VrRenderPassConfig used = config;

    redirect(VrGame::WaterPassCallSite, VrGame::DrawWorldUpdateWater,
      reinterpret_cast<const void*>(&VrRenderPasses::waterHook), "water reflection");
    redirect(VrGame::ShadowPassCallSite, VrGame::DrawWorldShadows,
      reinterpret_cast<const void*>(&VrRenderPasses::shadowsHook), "shadow map");

    redirect(VrGame::ScenePassCallSite, VrGame::DrawWorldDrawScene,
      reinterpret_cast<const void*>(&VrRenderPasses::sceneHook), "scene");
    redirect(VrGame::FirstPersonPassCallSite, VrGame::DrawWorldFirstPerson,
      reinterpret_cast<const void*>(&VrRenderPasses::firstPersonHook), "first-person");
    redirect(VrGame::ImageSpacePassCallSite, VrGame::DrawWorldImageSpace,
      reinterpret_cast<const void*>(&VrRenderPasses::imageSpaceHook), "image space");

    if (used.handsDepthTest) {
      // JIP LN holds this call for its ToggleDepthClear command
      used.handsDepthTest = VrGameMemory::chainCall(VrGame::FirstPersonDepthClearSite,
        VrGame::RendererClearBuffer, reinterpret_cast<const void*>(&VrRenderPasses::firstPersonClearHook),
        &g_clearBuffer);

      Logger::info(used.handsDepthTest
        ? "VR: The hands and the weapon are hidden by the world in front of them"
        : "VR: The depth clear of the first-person render was not found, the hands are drawn over the world");
    }

    std::unique_ptr<VrRenderPasses> passes(new VrRenderPasses(used));
    passes->m_scissorFound = VrGameMemory::callsTo(VrGame::EnableScissorCallSite, VrGame::EnableFullScreenScissor)
                          && VrGameMemory::callsTo(VrGame::DisableScissorCallSite, VrGame::DisableFullScreenScissor);
    g_renderPasses = passes.get();
    return passes;
  }


  void VrRenderPasses::beginEye(uint32_t eye) {
    m_opaqueHandled = false;
    m_eye      = eye;
    m_eyeStart = high_resolution_clock::now();

    if (m_gpuTimer)
      m_eyeGpuToken = m_gpuTimer->begin(VrGpuSection::pass(eye, VrRenderPass::Eye));

    if (m_cpuSampler)
      m_phaseBeforeEye = m_cpuSampler->setPhase(vrCpuEyePhase(eye, VrRenderPass::Eye));
  }


  void VrRenderPasses::endEye() {
    if (m_eye == NoEye)
      return;

    endWorld();

    if (m_gpuTimer)
      m_gpuTimer->end(m_eyeGpuToken);

    if (m_cpuSampler)
      m_cpuSampler->setPhase(m_phaseBeforeEye);

    auto ms = std::chrono::duration<double, std::milli>(high_resolution_clock::now() - m_eyeStart).count();
    m_profile.add(m_eye, VrRenderPass::Eye, ms);
    m_eye = NoEye;
  }


  void VrRenderPasses::endFrame() {
    bool full = m_profile.endFrame();
    m_lastFrame = m_profile.lastFrame();

    if (full) {
      logWindow();
      m_profile.reset();
    }
  }


  void VrRenderPasses::setSceneScissor(const VrScopeArea* area) {
    m_sceneScissor = area;
  }


  template<typename Fn>
  uintptr_t VrRenderPasses::runPass(VrRenderPass pass, Fn&& fn) {
    if (m_eye == NoEye)
      return fn();

    uint32_t eye = m_eye;
    uint32_t gpuToken = m_gpuTimer
      ? m_gpuTimer->begin(VrGpuSection::pass(eye, pass))
      : VrGpuTimer::NoToken;

    auto start = high_resolution_clock::now();
    uintptr_t result;

    { VrCpuPhaseScope phase(m_cpuSampler, vrCpuEyePhase(eye, pass));
      result = fn();
    }

    if (m_gpuTimer)
      m_gpuTimer->end(gpuToken);

    m_profile.add(eye, pass,
      std::chrono::duration<double, std::milli>(high_resolution_clock::now() - start).count());
    return result;
  }


  template<typename Fn>
  uintptr_t VrRenderPasses::runScene(Fn&& fn) {
    if (!m_sceneScissor || !m_scissorFound)
      return runPass(VrRenderPass::Scene, std::forward<Fn>(fn));

    game<EnableScissorFn>(VrGame::EnableFullScreenScissor)(
      int32_t(m_sceneScissor->left),  int32_t(m_sceneScissor->top),
      int32_t(m_sceneScissor->right), int32_t(m_sceneScissor->bottom));

    uintptr_t result = runPass(VrRenderPass::Scene, std::forward<Fn>(fn));

    game<DisableScissorFn>(VrGame::DisableFullScreenScissor)();
    return result;
  }


  void VrRenderPasses::beginWorld() {
    if (m_eye == NoEye || m_inWorld)
      return;

    m_inWorld = true;

    if (m_beginWorld)
      m_beginWorld(m_eye);
  }


  void VrRenderPasses::endWorld() {
    if (!m_inWorld)
      return;

    m_inWorld = false;

    if (m_endWorld)
      m_endWorld();
  }


  void VrRenderPasses::logWindow() {
    auto times = [this] (VrRenderPass pass) {
      return str::format(
        fixed(m_profile.averageMs(0, pass)), "/", fixed(m_profile.maxMs(0, pass)), " | ",
        fixed(m_profile.averageMs(1, pass)), "/", fixed(m_profile.maxMs(1, pass)));
    };

    Logger::info(str::format("VR: Render per eye over ", m_profile.frames(),
      " frames, average/longest ms for the left | right eye: whole eye ", times(VrRenderPass::Eye),
      ", shadow maps ", times(VrRenderPass::Shadows),
      ", water ", times(VrRenderPass::Water),
      ", scene ", times(VrRenderPass::Scene),
      ", first person ", times(VrRenderPass::FirstPerson),
      ", image space ", times(VrRenderPass::ImageSpace),
      ", rest of the eye ", fixed(m_profile.otherMs(0)), " | ", fixed(m_profile.otherMs(1))));
  }


  uintptr_t __fastcall VrRenderPasses::waterHook(void* main, void* unused) {
    auto original = game<PassFn>(VrGame::DrawWorldUpdateWater);

    if (!g_renderPasses)
      return original(main, nullptr);

    return g_renderPasses->runPass(VrRenderPass::Water,
      [&] { return original(main, nullptr); });
  }


  uintptr_t __fastcall VrRenderPasses::shadowsHook(void* main, void* unused) {
    auto original = game<PassFn>(VrGame::DrawWorldShadows);

    if (!g_renderPasses)
      return original(main, nullptr);

    return g_renderPasses->runPass(VrRenderPass::Shadows,
      [&] { return original(main, nullptr); });
  }


  // Share one chain with visibility queries, even when culling is toggled
  // at runtime. Both consumers need the same opaque depth before resolve.
  bool VrRenderPasses::ensureOpaqueHook() {
    static const bool installed = VrGameMemory::chainCall(VrGame::SceneOpaqueCallSite,
      VrGame::RenderScenePreResolveDepth, reinterpret_cast<const void*>(&opaqueHook), &g_opaque);
    return installed;
  }


  void __cdecl VrRenderPasses::opaqueHook(void* camera, void* accumulator, uint32_t flag) {
    using OpaqueFn = void (__cdecl*)(void*, void*, uint32_t);
    game<OpaqueFn>(g_opaque)(camera, accumulator, flag);
    VrOcclusionCulling::afterOpaque(camera);
    auto* passes = g_renderPasses;
    if (passes && passes->m_inWorld && passes->m_eye != NoEye && !passes->m_opaqueHandled
     && passes->m_afterOpaque && passes->m_afterOpaque(camera))
      passes->m_opaqueHandled = true;
  }


  uintptr_t __fastcall VrRenderPasses::sceneHook(void* main, void* unused,
      uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d) {
    auto original = game<Pass4Fn>(VrGame::DrawWorldDrawScene);

    if (!g_renderPasses)
      return original(main, nullptr, a, b, c, d);

    g_renderPasses->beginWorld();

    uintptr_t result = g_renderPasses->runScene(
      [&] { return original(main, nullptr, a, b, c, d); });

    if (g_renderPasses->m_inWorld && g_renderPasses->m_sceneFinish)
      g_renderPasses->m_sceneFinish();

    // The second argument is the game's bRenderHands, a bool. Without it,
    // the first-person pass does not run.
    if (!(b & 0xFF) && g_renderPasses->m_beforeFirstPerson)
      g_renderPasses->m_beforeFirstPerson();

    return result;
  }


  uintptr_t __fastcall VrRenderPasses::firstPersonHook(void* main, void* unused,
      uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d) {
    auto original = game<Pass4Fn>(VrGame::DrawWorldFirstPerson);

    if (!g_renderPasses)
      return original(main, nullptr, a, b, c, d);

    if (g_renderPasses->m_beforeFirstPerson)
      g_renderPasses->m_beforeFirstPerson();

    uintptr_t result = g_renderPasses->runPass(VrRenderPass::FirstPerson,
      [&] { return original(main, nullptr, a, b, c, d); });

    if (g_renderPasses->m_afterFirstPerson)
      g_renderPasses->m_afterFirstPerson();

    return result;
  }


  uintptr_t __fastcall VrRenderPasses::imageSpaceHook(void* main, void* unused,
      uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d) {
    auto original = game<Pass4Fn>(VrGame::DrawWorldImageSpace);

    if (!g_renderPasses)
      return original(main, nullptr, a, b, c, d);

    g_renderPasses->endWorld();

    return g_renderPasses->runPass(VrRenderPass::ImageSpace,
      [&] { return original(main, nullptr, a, b, c, d); });
  }


  void __fastcall VrRenderPasses::firstPersonClearHook(void* renderer, void* unused,
      const void* rect, uint32_t flags) {
    // The world's depth stays for the first-person model
    if (g_renderPasses && g_renderPasses->m_config.handsDepthTest)
      flags &= ~VrGame::ClearDepthBuffer;

    if (flags)
      game<ClearFn>(g_clearBuffer)(renderer, nullptr, rect, flags);
  }

}
