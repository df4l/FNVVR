#pragma once

#include "../d3d9_include.h"
#include "vr_ao_scene.h"
#include "vr_sun.h"
#include "vr_graphics.h"
#include "../../util/com/com_pointer.h"

namespace dxvk {

  // Only the scene uses this pair. Resolve back before refraction, hands and UI.
  class VrSceneScale {
    Com<IDirect3DSurface9> m_original, m_originalZ, m_color, m_depth, m_resolved;
    Com<IDirect3DTexture9> m_image, m_z;
    Com<IDirect3DPixelShader9> m_copy;
    Com<IDirect3DStateBlock9> m_state;
    D3DVIEWPORT9 m_view={};
    RECT m_scissor={};
    D3DSURFACE_DESC m_desc={};
    D3DFORMAT m_depthFormat=D3DFMT_UNKNOWN;
    VrExtent m_failed={};
    bool prepare(IDirect3DDevice9*,D3DSURFACE_DESC,D3DFORMAT);
    void restore(IDirect3DDevice9*);
  public:
    bool active() const { return bool(m_original); }
    void begin(IDirect3DDevice9*, IDirect3DSurface9*, VrExtent recommended, VrExtent output);
    void finish(IDirect3DDevice9*);
  };

  // One scratch set reused in command order. No previous eye or frame is sampled.
  class VrWorldAo {
  public:
    explicit VrWorldAo(IDirect3DDevice9* device, const VrGraphics& options = {});
    bool configure(const VrGraphics& options) {
      if (options.index[VrGraphics::Ao]!=m_options.index[VrGraphics::Ao] ||
          options.index[VrGraphics::Sun]!=m_options.index[VrGraphics::Sun]) return false;
      m_options=options;
      return true;
    }
    bool enabled() const { return m_size != 0; }
    void beginFrame(VrVector3 centre);
    void draw(void* camera);

  private:
    bool prepare(const D3DSURFACE_DESC& depth);
    bool pass(IDirect3DSurface9* target, IDirect3DTexture9* input,
              IDirect3DPixelShader9* shader, UINT width, UINT height);

    IDirect3DDevice9* m_device;
    VrGraphics m_options;
    UINT m_sunSize=0;
    bool m_useAo=false;
    UINT m_size = 0, m_width = 0, m_height = 0;
    Com<IDirect3DPixelShader9> m_geometry, m_filter, m_composite;
    Com<IDirect3DTexture9> m_depth, m_ao[2];
    Com<IDirect3DSurface9> m_surface[2];
    Com<IDirect3DStateBlock9> m_state;
    VrAoScene m_scene, m_farScene;
    VrAoRefresh m_farRefresh;
    Com<IDirect3DVolumeTexture9> m_farVolume;
    float m_farEnd = 0;
    bool m_farReady = false, m_farFailed = false;
    bool upload(const VrAoGrid& grid, Com<IDirect3DVolumeTexture9>& texture);
    VrAoRefresh m_refresh;
    VrAoRefresh m_visible, m_farVisible;
    float m_visibleEnd=0;
    bool m_nearReady=false;
    double m_aoFrameMs=0, m_aoPeakMs=0;
    unsigned m_updates=0, m_uploads=0;
    double m_gridMs=0;
    VrSun m_sun;
    Com<IDirect3DVolumeTexture9> m_volume;
    bool m_ready = false;
    bool m_warned = false;
    VrVector3 m_centre;
    VrAoRange m_fade, m_sunFade;
    unsigned m_frame = 0, m_draws = 0;
  };

}
