#pragma once

#include "../d3d9_include.h"
#include "../../util/com/com_pointer.h"
#include "vr_game_camera.h"

namespace dxvk {

  // One scratch set reused in command order. No previous eye or frame is sampled.
  class VrHbao {
  public:
    explicit VrHbao(IDirect3DDevice9* device);
    bool enabled() const { return m_size != 0; }
    void draw(const VrGameCameraState& camera);

  private:
    bool prepare(const D3DSURFACE_DESC& depth);
    bool pass(IDirect3DSurface9* target, IDirect3DTexture9* input,
              IDirect3DPixelShader9* shader, UINT width, UINT height);

    IDirect3DDevice9* m_device;
    UINT m_size = 0, m_width = 0, m_height = 0;
    Com<IDirect3DPixelShader9> m_horizon, m_filter, m_composite;
    Com<IDirect3DTexture9> m_depth, m_ao[2];
    Com<IDirect3DSurface9> m_surface[2];
    Com<IDirect3DStateBlock9> m_state;
    bool m_warned = false;
  };

}
