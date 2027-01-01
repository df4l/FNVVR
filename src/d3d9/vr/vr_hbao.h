#pragma once

#include "../d3d9_include.h"
#include "vr_ao_scene.h"
#include "vr_sun.h"
#include "../../util/com/com_pointer.h"

namespace dxvk {

  // One scratch set reused in command order. No previous eye or frame is sampled.
  class VrWorldAo {
  public:
    explicit VrWorldAo(IDirect3DDevice9* device);
    bool enabled() const { return m_size != 0; }
    void beginFrame(VrVector3 centre);
    void draw(void* camera);

  private:
    bool prepare(const D3DSURFACE_DESC& depth);
    bool pass(IDirect3DSurface9* target, IDirect3DTexture9* input,
              IDirect3DPixelShader9* shader, UINT width, UINT height);

    IDirect3DDevice9* m_device;
    UINT m_size = 0, m_width = 0, m_height = 0;
    Com<IDirect3DPixelShader9> m_geometry, m_filter, m_composite;
    Com<IDirect3DTexture9> m_depth, m_ao[2];
    Com<IDirect3DSurface9> m_surface[2];
    Com<IDirect3DStateBlock9> m_state;
    VrAoScene m_scene;
    VrSun m_sun;
    Com<IDirect3DVolumeTexture9> m_volume;
    bool m_ready = false;
    bool m_warned = false;
    VrVector3 m_centre;
    VrAoRange m_fade;
    unsigned m_frame = 0, m_draws = 0;
  };

}
