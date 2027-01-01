#include "../d3d9_device.h"
#include "vr_hbao.h"
#include "../d3d9_buffer.h"
#include "vr_mesh_reader.h"
#include "vr_mesh_positions.h"
#include "vr_game_depth.h"
#include "vr_game_addresses.h"
#include "vr_game_memory.h"
#include <algorithm>
#include <cwchar>
#include <chrono>
#include "vr_game_space.h"
#include "vr_module_path.h"
#include "vr_occlusion_culling.h"
#include "../../util/log/log.h"
#include "../../util/util_string.h"

#include <shlobj.h>
#include <vector>
#include <cstring>
#include <cmath>

namespace dxvk {
  namespace {
    constexpr D3DFORMAT Intz = D3DFORMAT(MAKEFOURCC('I','N','T','Z'));

    // Resolve once, then read the live settings once per stereo pair.
    // Other executables fall back to the profile instead of a fixed address.
    const float* shadowSetting(uintptr_t address, const char* key) {
      if (!VrGameMemory::readable(address, VrGame::SettingName + sizeof(uintptr_t))) return nullptr;
      auto name = *reinterpret_cast<const uintptr_t*>(address + VrGame::SettingName);
      size_t length = std::strlen(key) + 1;
      if (!VrGameMemory::readable(name,length) || std::memcmp(reinterpret_cast<const void*>(name),key,length))
        return nullptr;
      return reinterpret_cast<const float*>(address + VrGame::SettingValue);
    }

    float profileDistance(const wchar_t* key) {
      wchar_t docs[MAX_PATH] = {};
      if (FAILED(SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, SHGFP_TYPE_CURRENT, docs)))
        return 200.f;
      std::wstring dir = std::wstring(docs) + L"\\My Games\\FalloutNV\\";
      float result = 200.f;
      for (auto file : {L"Fallout.ini", L"FalloutPrefs.ini", L"FalloutCustom.ini"}) {
        wchar_t value[64] = {};
        if (GetPrivateProfileStringW(L"Display",key,L"",value,64,(dir+file).c_str())) {
          wchar_t* end = nullptr;
          float parsed = std::wcstof(value,&end);
          if (end != value && std::isfinite(parsed) && parsed >= 0) result = parsed;
        }
      }
      return result;
    }

    VrAoRange shadowRange() {
      static const float* start = shadowSetting(VrGame::SettingShadowFadeStart,"fShadowLODStartFade:Display");
      static const float* range = shadowSetting(VrGame::SettingShadowFadeRange,"fShadowLODRange:Display");
      static const float iniStart = start ? 0.f : profileDistance(L"fShadowLODStartFade");
      static const float iniRange = range ? 0.f : profileDistance(L"fShadowLODRange");
      return VrAoRange::fromShadows(start ? *start : iniStart, range ? *range : iniRange);
    }

    UINT shadowSize() {
      wchar_t docs[MAX_PATH] = {};
      if (FAILED(SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, SHGFP_TYPE_CURRENT, docs)))
        return 1024;
      std::wstring dir = std::wstring(docs) + L"\\My Games\\FalloutNV\\";
      auto read = [&dir](LPCWSTR key, int fallback) {
        int base = GetPrivateProfileIntW(L"Display", key, fallback, (dir + L"Fallout.ini").c_str());
        return GetPrivateProfileIntW(L"Display", key, base, (dir + L"FalloutPrefs.ini").c_str());
      };
      if (!read(L"bDrawShadows", 1))
        return 0;
      UINT edge = read(L"iShadowMapResolution", 1024);
      return edge >= 128 && edge <= 2048 ? edge : 1024;
    }

    bool loadShader(IDirect3DDevice9* device, const wchar_t* name, IDirect3DPixelShader9** out) {
      auto root = vrModuleDirectory();
      if (root.empty()) return false;
      auto path = root + L"fnvvr\\worldao_" + name + L".cso";
      HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
      if (file == INVALID_HANDLE_VALUE) return false;
      DWORD bytes = GetFileSize(file, nullptr), count = 0;
      std::vector<DWORD> code(bytes <= 65536 && bytes % 4 == 0 ? bytes / 4 : 0);
      bool ok = code.size() >= 2 && ReadFile(file, code.data(), bytes, &count, nullptr) && count == bytes;
      CloseHandle(file);
      return ok && code.front() == D3DPS_VERSION(3,0) && code.back() == 0xffff
          && SUCCEEDED(device->CreatePixelShader(code.data(), out));
    }
  }

  // Only inspect buffers created by this DXVK instance. Do not lock a D3D
  // resource for readback, or wait on a GPU fence in the stereo pass.
  template<class Buffer,class Copy>
  static bool copyStatic(uintptr_t object, unsigned offset,unsigned bytes,Copy copy) {
    if (!object || !VrGameMemory::readable(object,sizeof(Buffer)) ||
        !Buffer::matchesImplementation(object)) return false;
    auto buffer=reinterpret_cast<Buffer*>(object);
    auto lock=buffer->GetParent()->LockDevice();
    auto src=buffer->GetCommonBuffer();
    auto desc=src->Desc();
    if ((desc->Usage&D3DUSAGE_DYNAMIC) || src->GetLockCount() || src->NeedsReadback() ||
        offset>desc->Size || bytes>desc->Size-offset) return false;
    if (desc->Type==D3DRTYPE_INDEXBUFFER && desc->Format!=D3D9Format::INDEX16) return false;
    auto slice=src->GetMappedSlice();
    if (!slice || !slice->mapPtr()) return false;
    return copy(reinterpret_cast<const uint8_t*>(slice->mapPtr())+offset);
  }

  bool vrPackedVertices(uintptr_t data,unsigned count,std::vector<VrVector3>& positions) {
    auto info=vrMeshRead<uintptr_t>(data,VrGame::GeometryBuffer);
    if (!info || !VrGameMemory::readable(info,0x54) ||
        vrMeshRead<unsigned>(info,0x18)!=count || !vrMeshRead<unsigned>(info,0x20)) return false;
    auto strides=vrMeshRead<uintptr_t>(info,0x24);
    auto chips=vrMeshRead<uintptr_t>(info,0x28);
    if (!VrGameMemory::readable(strides,4) || !VrGameMemory::readable(chips,sizeof(uintptr_t))) return false;
    unsigned stride=vrMeshRead<unsigned>(strides,0);
    auto chip=vrMeshRead<uintptr_t>(chips,0);
    if (stride<12 || stride>256 || !chip || !VrGameMemory::readable(chip,0x20)) return false;
    unsigned bytes=count*stride;
    if (bytes>vrMeshRead<unsigned>(chip,0x14)) return false;
    auto bound=vrMeshRead<VrVector3>(data,0x10);
    float radius=vrMeshRead<float>(data,0x1C);
    if (!(radius>0 && radius<1.e6f)) return false;
    return copyStatic<D3D9VertexBuffer>(vrMeshRead<uintptr_t>(chip,8),vrMeshRead<unsigned>(chip,12),bytes,
      [&](const uint8_t* src) {
        return vrUnpackPositions(src,count,stride,bound,radius,positions);
      });
  }

  bool vrPackedIndices(uintptr_t data,unsigned count,std::vector<uint16_t>& out) {
    auto info=vrMeshRead<uintptr_t>(data,VrGame::GeometryBuffer);
    if (!info || !VrGameMemory::readable(info,0x54) ||
        vrMeshRead<unsigned>(info,0x2C)!=count || vrMeshRead<unsigned>(info,0x30)<2*count) return false;
    return copyStatic<D3D9IndexBuffer>(vrMeshRead<uintptr_t>(info,0x34),0,count*2,[&](const uint8_t* src) {
      out.resize(count);
      std::memcpy(out.data(),src,count*2);
      return true;
    });
  }

  bool VrSceneScale::prepare(IDirect3DDevice9* d,D3DSURFACE_DESC c,D3DFORMAT z) {
    if (m_color && m_depth && c.Width==m_desc.Width && c.Height==m_desc.Height &&
        c.Format==m_desc.Format && c.MultiSampleType==m_desc.MultiSampleType &&
        c.MultiSampleQuality==m_desc.MultiSampleQuality && z==m_depthFormat) return true;
    m_color=nullptr;
    m_depth=nullptr;
    m_resolved=nullptr;
    m_image=nullptr;
    m_z=nullptr;
    if ((!m_copy && !loadShader(d,L"scale",&m_copy)) ||
        FAILED(d->CreateTexture(c.Width,c.Height,1,D3DUSAGE_RENDERTARGET,c.Format,D3DPOOL_DEFAULT,&m_image,nullptr)) ||
        FAILED(m_image->GetSurfaceLevel(0,&m_resolved)) ||
        FAILED(d->CreateTexture(c.Width,c.Height,1,D3DUSAGE_DEPTHSTENCIL,Intz,D3DPOOL_DEFAULT,&m_z,nullptr))) return false;
    if (c.MultiSampleType==D3DMULTISAMPLE_NONE) {
      m_color=m_resolved;
      if (FAILED(m_z->GetSurfaceLevel(0,&m_depth))) return false;
    } else if (FAILED(d->CreateRenderTarget(c.Width,c.Height,c.Format,c.MultiSampleType,c.MultiSampleQuality,
                 FALSE,&m_color,nullptr)) ||
               FAILED(d->CreateDepthStencilSurface(c.Width,c.Height,z,c.MultiSampleType,c.MultiSampleQuality,
                 FALSE,&m_depth,nullptr))) return false;
    m_desc=c;
    m_depthFormat=z;
    Logger::info(str::format("VR: scene render per eye ",c.Width,"x",c.Height));
    return true;
  }

  void VrSceneScale::restore(IDirect3DDevice9* d) {
    static_cast<D3D9DeviceEx*>(d)->SetVrSceneTargets({});
    d->SetDepthStencilSurface(nullptr);
    d->SetRenderTarget(0,m_original.ptr());
    d->SetDepthStencilSurface(m_originalZ.ptr());
    d->SetViewport(&m_view);
    d->SetScissorRect(&m_scissor);
    m_original=nullptr;
    m_originalZ=nullptr;
  }

  void VrSceneScale::begin(IDirect3DDevice9* d,IDirect3DSurface9* game,VrExtent recommended,VrExtent output) {
    if (active()) return;
    if (output.width==m_failed.width && output.height==m_failed.height) return;
    m_failed={};
    if (output.width==recommended.width && output.height==recommended.height) {
      if (m_color || m_copy) *this=VrSceneScale{};
      return;
    }
    Com<IDirect3DSurface9> rt,ds,other;
    D3DSURFACE_DESC native={},c={},z={};
    if (FAILED(game->GetDesc(&native)) || FAILED(d->GetRenderTarget(0,&rt)) || !rt ||
        FAILED(d->GetDepthStencilSurface(&ds)) || !ds || FAILED(rt->GetDesc(&c)) || FAILED(ds->GetDesc(&z)) ||
        FAILED(d->GetViewport(&m_view)) || FAILED(d->GetScissorRect(&m_scissor)) ||
        c.Width!=native.Width || c.Height!=native.Height || z.Width!=c.Width || z.Height!=c.Height ||
        m_view.X || m_view.Y || m_view.Width!=c.Width || m_view.Height!=c.Height ||
        (z.Format!=D3DFMT_D24S8 && z.Format!=D3DFMT_D24X8 && z.Format!=Intz)) return;
    for (DWORD i=1;i<4;i++) if (SUCCEEDED(d->GetRenderTarget(i,&other)) && other) return;
    auto size=VrGraphics::scene({c.Width,c.Height},recommended,output);
    c.Width=size.width;
    c.Height=size.height;
    if (!prepare(d,c,z.Format) || (!m_state && FAILED(d->CreateStateBlock(D3DSBT_ALL,&m_state)))) {
      *this=VrSceneScale{};
      m_failed=output;
      Logger::warn("VR: scene scale unavailable, keeping native rendering");
      return;
    }
    m_original=rt;
    m_originalZ=ds;
    D3DVIEWPORT9 vp={0,0,c.Width,c.Height,m_view.MinZ,m_view.MaxZ};
    DWORD clear=D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER;
    if (z.Format!=D3DFMT_D24X8 || c.MultiSampleType==D3DMULTISAMPLE_NONE) clear|=D3DCLEAR_STENCIL;
    if (FAILED(d->SetDepthStencilSurface(nullptr)) || FAILED(d->SetRenderTarget(0,m_color.ptr())) ||
        FAILED(d->SetDepthStencilSurface(m_depth.ptr())) || FAILED(d->SetViewport(&vp)) ||
        FAILED(d->Clear(0,nullptr,clear,0,vrGameDepthClear(),0))) {
      restore(d);
      *this=VrSceneScale{};
      m_failed=output;
      Logger::warn("VR: failed to bind scene scale, keeping native rendering");
      return;
    }
    RECT full={0,0,LONG(c.Width),LONG(c.Height)};
    d->SetScissorRect(&full);
    static_cast<D3D9DeviceEx*>(d)->SetVrSceneTargets({rt.ptr(),ds.ptr(),m_color.ptr(),m_depth.ptr(),
      native.Width,native.Height,c.Width,c.Height});
  }

  void VrSceneScale::finish(IDirect3DDevice9* d) {
    if (!active()) return;
    auto device=static_cast<D3D9DeviceEx*>(d);
    auto dest=m_original;
    auto destZ=m_originalZ;
    auto width=float(m_view.Width)-.5f, height=float(m_view.Height)-.5f;
    struct Vertex {float x,y,z,w,u,v;};
    Vertex quad[]={{-.5f,-.5f,0,1,0,0},{width,-.5f,0,1,1,0},
                   {-.5f,height,0,1,0,1},{width,height,0,1,1,1}};
    restore(d);
    if (FAILED(m_state->Capture())) {
      d->StretchRect(m_color.ptr(),nullptr,dest.ptr(),nullptr,D3DTEXF_LINEAR);
      return;
    }
    bool ready=true;
    if (m_desc.MultiSampleType!=D3DMULTISAMPLE_NONE) {
      ready=SUCCEEDED(d->StretchRect(m_color.ptr(),nullptr,m_resolved.ptr(),nullptr,D3DTEXF_NONE)) &&
            SUCCEEDED(d->SetDepthStencilSurface(m_depth.ptr())) && SUCCEEDED(d->SetTexture(0,m_z.ptr()));
      if (ready) {
        auto lock=device->LockDevice();
        device->ResolveZ();
      }
      d->SetDepthStencilSurface(destZ.ptr());
    }
    for (auto rs:{D3DRS_ALPHABLENDENABLE,D3DRS_ALPHATESTENABLE,D3DRS_STENCILENABLE,D3DRS_FOGENABLE,
        D3DRS_LIGHTING,D3DRS_CLIPPLANEENABLE,D3DRS_SCISSORTESTENABLE,D3DRS_SRGBWRITEENABLE,
        D3DRS_DEPTHBIAS,D3DRS_SLOPESCALEDEPTHBIAS}) d->SetRenderState(rs,0);
    d->SetRenderState(D3DRS_ZENABLE,D3DZB_TRUE);
    d->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
    d->SetRenderState(D3DRS_ZFUNC,D3DCMP_ALWAYS);
    d->SetRenderState(D3DRS_COLORWRITEENABLE,15);
    d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
    d->SetRenderState(D3DRS_FILLMODE,D3DFILL_SOLID);
    d->SetRenderState(D3DRS_MULTISAMPLEMASK,~0u);
    for (DWORD i=0;i<2;++i) {
      d->SetSamplerState(i,D3DSAMP_MINFILTER,i?D3DTEXF_LINEAR:D3DTEXF_POINT);
      d->SetSamplerState(i,D3DSAMP_MAGFILTER,i?D3DTEXF_LINEAR:D3DTEXF_POINT);
      d->SetSamplerState(i,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
      d->SetSamplerState(i,D3DSAMP_SRGBTEXTURE,FALSE);
      d->SetSamplerState(i,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);
      d->SetSamplerState(i,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
    }
    d->SetStreamSourceFreq(0,1);
    d->SetTextureStageState(0,D3DTSS_TEXCOORDINDEX,0);
    d->SetTextureStageState(0,D3DTSS_TEXTURETRANSFORMFLAGS,D3DTTFF_DISABLE);
    if (!ready || FAILED(d->SetVertexShader(nullptr)) || FAILED(d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1)) ||
        FAILED(d->SetTexture(0,m_z.ptr())) || FAILED(d->SetTexture(1,m_image.ptr())) ||
        FAILED(d->SetPixelShader(m_copy.ptr())) || FAILED(d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,quad,sizeof(Vertex)))) {
      d->StretchRect(m_color.ptr(),nullptr,dest.ptr(),nullptr,D3DTEXF_LINEAR);
      Logger::warn("VR: scene resolve could only restore color");
    }
    m_state->Apply();
  }

  VrWorldAo::VrWorldAo(IDirect3DDevice9* device, const VrGraphics& options)
  : m_device(device), m_options(options) {
    auto launcher=shadowSize();
    m_sunSize=options.quality(VrGraphics::Sun,launcher);
    m_size=options.quality(VrGraphics::Ao,launcher);
    m_useAo=m_size!=0;
    if (!m_useAo && m_sunSize) m_size=128;
    if (!m_size) {
      Logger::info("VR: world AO and sunlight disabled by graphics settings");
      return;
    }
    const wchar_t* tier = m_size <= 512 ? L"low" : m_size <= 1024 ? L"medium" : L"high";
    if (!loadShader(device, tier, &m_geometry) || !loadShader(device, L"filter", &m_filter)
     || !loadShader(device, L"composite", &m_composite)) {
      Logger::warn("VR: world AO disabled, could not load fnvvr/worldao_*.cso");
      m_size = 0;
    }
  }

  bool VrWorldAo::prepare(const D3DSURFACE_DESC& depth) {
    if (m_depth && depth.Width == m_width && depth.Height == m_height) return true;
    m_depth = nullptr;
    if (FAILED(m_device->CreateTexture(depth.Width, depth.Height, 1, D3DUSAGE_DEPTHSTENCIL,
          Intz, D3DPOOL_DEFAULT, &m_depth, nullptr))) return false;
    for (unsigned i = 0; i < 2; ++i) {
      if (m_useAo && !m_ao[i] && (FAILED(m_device->CreateTexture(m_size, m_size, 1, D3DUSAGE_RENDERTARGET,
            D3DFMT_G16R16F, D3DPOOL_DEFAULT, &m_ao[i], nullptr))
       || FAILED(m_ao[i]->GetSurfaceLevel(0, &m_surface[i])))) return false;
    }
    m_width = depth.Width;
    m_height = depth.Height;
    Logger::info(str::format("VR: world AO per eye ", m_size, "x", m_size, ", world depth ", m_width, "x", m_height));
    return true;
  }

  bool VrWorldAo::pass(IDirect3DSurface9* target, IDirect3DTexture9* input,
      IDirect3DPixelShader9* shader, UINT width, UINT height) {
    struct Vertex { float x,y,z,w,u,v; };
    const float r = float(width)-0.5f, b = float(height)-0.5f;
    const Vertex quad[] = {
      {-0.5f,-0.5f,0,1,0,0}, {r,-0.5f,0,1,1,0},
      {-0.5f,b,0,1,0,1}, {r,b,0,1,1,1}
    };
    D3DVIEWPORT9 vp = {0,0,width,height,0,1};
    return SUCCEEDED(m_device->SetTexture(1, nullptr))
        && SUCCEEDED(m_device->SetRenderTarget(0, target))
        && SUCCEEDED(m_device->SetViewport(&vp))
        && SUCCEEDED(m_device->SetTexture(1, input))
        && SUCCEEDED(m_device->SetPixelShader(shader))
        && SUCCEEDED(m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex)));
  }

  void VrWorldAo::beginFrame(VrVector3 centre) {
    m_aoFrameMs=0;
    m_ready = false;
    if (!m_size) return;
    if (!std::isfinite(centre.x) || !std::isfinite(centre.y) || !std::isfinite(centre.z)) return;
    m_centre = centre;
    auto base=shadowRange();
    float aoScale=m_options.distance(VrGraphics::AoDistance);
    float sunScale=m_options.distance(VrGraphics::SunDistance);
    m_fade={base.start*aoScale,base.end*aoScale};
    m_sunFade={base.start*sunScale,base.end*sunScale};
    ++m_frame;
    if (!m_useAo || m_options.index[VrGraphics::Mode]==2) {
      // Do not publish a pre-switch job after returning from Screen mode.
      m_refresh=m_visible=m_farRefresh=m_farVisible={};
      m_nearReady=m_farReady=false;
      m_ready=true;
      return;
    }
    // Only the world-space volume is cached. Use fresh depth, eye poses
    // and screen-space targets every frame, including on skipped updates.
    auto root=vrMeshRead<uintptr_t>(VrGame::ShadowSceneNodes,0);
    auto player=vrMeshRead<uintptr_t>(VrGame::Player,0);
    auto cell=player ? vrMeshRead<uintptr_t>(player,VrGame::RefParentCellOffset) : 0;
    auto start=std::chrono::steady_clock::now();
    auto valid=[&](const VrAoRefresh& r,float radius) {
      auto delta=centre-r.centre;
      return r.frame && r.root==root && r.cell==cell && vrDot(delta,delta)<radius*radius;
    };
    // A worker owns the back grid until poll succeeds. No waiting and
    // no per-eye swaps. A stale completion is never bound to the new scene.
    bool completed=m_scene.poll();
    if (completed) {
      m_visible=m_refresh;
      if (!valid(m_visible,48.f) || m_frame-m_visible.frame>8) m_volume=nullptr;
      else if (!m_volume || m_scene.changed) {
        if (upload(m_scene.grid,m_volume)) ++m_uploads;
        else m_volume=nullptr;
      }
    }
    m_nearReady=m_volume && valid(m_visible,48.f) && m_frame-m_visible.frame<=8;
    bool refresh=!m_scene.pending && (!m_nearReady ||
      m_refresh.due(m_frame,root,cell,centre,m_scene.stats.actors));
    if (refresh) {
      m_scene.update(centre,m_size);
      m_refresh={m_frame,root,cell,centre};
      ++m_updates;
    }

    // Only the far worker sees the static groups. Prefer a different
    // frame from the fine snapshot, especially during cell transitions.
    if (m_farScene.poll()) {
      m_farVisible=m_farRefresh;
      m_visibleEnd=m_farEnd;
      if (!valid(m_farVisible,4.f*m_farScene.grid.pitch) || m_visibleEnd!=m_fade.end)
        m_farVolume=nullptr;
      else if ((!m_farVolume || m_farScene.changed) && !upload(m_farScene.grid,m_farVolume)) {
        m_farFailed=true;
        m_farVolume=nullptr;
        Logger::warn("VR: far AO unavailable, keeping near AO");
      }
    }
    bool useFar=m_nearReady && !m_farFailed && m_fade.end>m_scene.grid.blendEnd();
    m_farReady=useFar && m_farVolume && m_visibleEnd==m_fade.end
      && valid(m_farVisible,4.f*m_farScene.grid.pitch);
    unsigned age=m_frame-m_farRefresh.frame;
    if (useFar && !m_farScene.pending && (!refresh || age>=16) &&
        (!m_farReady || age>=12 || !valid(m_farRefresh,2.f*m_farScene.grid.pitch))) {
      m_farScene.update(centre,m_size,m_fade.end);
      m_farRefresh={m_frame,root,cell,centre};
      m_farEnd=m_fade.end;
    }
    m_aoFrameMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    m_aoPeakMs=std::max(m_aoPeakMs,m_aoFrameMs);
    m_gridMs+=m_aoFrameMs;
    // A far-only contact still needs the fine grid for the blend.
    bool populated=(m_nearReady && m_scene.filled) || (m_farReady && m_farScene.filled);
    m_ready=m_sunSize || populated || m_options.index[VrGraphics::Mode]!=1;
    if (m_frame == 1 || m_frame == 90 || !(m_frame % 900)) {
      const auto& field = m_scene.grid.density;
      auto filled = m_scene.filled;
      Logger::info(str::format("VR: world AO x", m_options.strength(), " AO fade ",
        m_fade.start, " to ", m_fade.end, " sun fade ", m_sunFade.start, " to ", m_sunFade.end, " units, occupied cells ", filled, "/", field.size(),
        ", far pitch ",m_farReady ? m_farScene.grid.pitch : 0.f,
        ", far decoded ",m_farReady ? m_farScene.stats.decoded : 0u,
        ", groups ",m_scene.stats.groups,", opaque ",m_scene.stats.shapes,", unsupported ",m_scene.stats.unsupported,
        ", missing buffers ",m_scene.stats.missing,", decoded ",m_scene.stats.decoded,
        ", completed eye passes in previous window ", m_draws,
        ", volume updates ",m_updates,", uploads ",m_uploads,", main ms/update ",m_gridMs/std::max(1u,m_updates),", main peak ms ",m_aoPeakMs));
      m_aoPeakMs=m_gridMs=0;
      m_updates=m_uploads=0;
      m_draws = 0;
    }
  }

  bool VrWorldAo::upload(const VrAoGrid& grid, Com<IDirect3DVolumeTexture9>& texture) {
    UINT n = grid.side;
    D3DLOCKED_BOX box = {};
    if ((!texture && FAILED(m_device->CreateVolumeTexture(n,n,n,1,D3DUSAGE_DYNAMIC,
          D3DFMT_L8,D3DPOOL_DEFAULT,&texture,nullptr)))
     || FAILED(texture->LockBox(0,&box,nullptr,D3DLOCK_DISCARD))) {
      return false;
    }
    if (box.RowPitch == int(n) && box.SlicePitch == int(n*n)) {
      std::memcpy(box.pBits, grid.density.data(), grid.density.size());
    } else {
      for (UINT z=0;z<n;++z)
        for (UINT y=0;y<n;++y)
          std::memcpy(static_cast<uint8_t*>(box.pBits)+z*box.SlicePitch+y*box.RowPitch,
            grid.density.data()+(z*n+y)*n,n);
    }
    return SUCCEEDED(texture->UnlockBox(0));
  }


  void VrWorldAo::draw(void* camera) {
    if (!m_size || !m_ready) return;
    Com<IDirect3DSurface9> rt[4], ds;
    D3DSURFACE_DESC color = {}, depth = {};
    if (FAILED(m_device->GetRenderTarget(0, &rt[0])) || !rt[0] || FAILED(rt[0]->GetDesc(&color))
     || FAILED(m_device->GetDepthStencilSurface(&ds)) || !ds || FAILED(ds->GetDesc(&depth))
     || depth.Width != color.Width || depth.Height != color.Height
     || (depth.Format != D3DFMT_D24S8 && depth.Format != D3DFMT_D24X8 && depth.Format != Intz)) {
      if (!m_warned) Logger::warn("VR: world AO skipped, incompatible world target or depth");
      m_warned = true;
      return;
    }
    // NiDX9Renderer owns the current programmable projection. The legacy
    // fixed-function transform may still belong to another pass.
    auto renderer = *reinterpret_cast<void* const*>(VrGame::Renderer);
    VrOcclusionView view;
    VrDepthProjection projection;
    if (!renderer || !camera || !VrOcclusionCulling::readView(m_device, renderer, camera, view)
     || view.x || view.y || view.width != color.Width || view.height != color.Height
     || !view.depthProjection(vrGameDepthReversed(), projection)) {
      if (!m_warned) Logger::warn("VR: world AO skipped, opaque camera or projection mismatch");
      m_warned = true;
      return;
    }
    if (!prepare(depth) || (!m_state && FAILED(m_device->CreateStateBlock(D3DSBT_ALL, &m_state)))
     || FAILED(m_state->Capture())) {
      Logger::warn("VR: world AO disabled, cannot allocate targets or capture state");
      m_size = 0;
      return;
    }
    for (DWORD i = 1; i < 4; ++i) m_device->GetRenderTarget(i, &rt[i]);
    auto render = [&]() {
      // A single-level INTZ texture can be sampled directly once detached.
      // Keep the normal resolve for MSAA, standalone surfaces and other formats.
      Com<IDirect3DTexture9> direct;
      if (depth.Format == Intz && depth.MultiSampleType == D3DMULTISAMPLE_NONE
          && SUCCEEDED(ds->GetContainer(__uuidof(IDirect3DTexture9),
                reinterpret_cast<void**>(&direct))) && direct && direct->GetLevelCount()==1) {
        if (FAILED(m_device->SetDepthStencilSurface(nullptr))
         || FAILED(m_device->SetTexture(0, direct.ptr()))) return false;
      } else {
        if (FAILED(m_device->SetTexture(0, m_depth.ptr()))) return false;
        auto device = static_cast<D3D9DeviceEx*>(m_device);
        {
          auto lock = device->LockDevice();
          device->ResolveZ();
        }
        if (FAILED(m_device->SetDepthStencilSurface(nullptr))) return false;
      }
      for (DWORD i = 1; i < 4; ++i)
        if (rt[i]) m_device->SetRenderTarget(i, nullptr);
      m_device->SetVertexShader(nullptr);

      m_device->SetStreamSourceFreq(0, 1);
      m_device->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
      m_device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
      for (auto state : {D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_STENCILENABLE, D3DRS_ALPHATESTENABLE,
           D3DRS_SCISSORTESTENABLE, D3DRS_FOGENABLE, D3DRS_LIGHTING, D3DRS_CLIPPLANEENABLE,
           D3DRS_SRGBWRITEENABLE, D3DRS_ALPHABLENDENABLE, D3DRS_SEPARATEALPHABLENDENABLE})
        m_device->SetRenderState(state, FALSE);
      m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
      m_device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
      m_device->SetRenderState(D3DRS_MULTISAMPLEMASK, 0xffffffffu);
      m_device->SetRenderState(D3DRS_COLORWRITEENABLE, 7);
      if (m_sunSize) m_sun.update(m_device,m_frame,m_centre,m_sunFade.end,m_sunSize,m_aoFrameMs);
      bool volume=m_useAo && m_nearReady && m_options.index[VrGraphics::Mode]!=2
          && (m_scene.filled || (m_farReady && m_farScene.filled));
      bool useAO=m_useAo && (volume || m_options.index[VrGraphics::Mode]!=1);
      if (!useAO && !m_sun.active()) return true;
      if (FAILED(m_device->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1))) return false;
      for (DWORD i = 0; i < 2; ++i) {
        m_device->SetSamplerState(i, D3DSAMP_MINFILTER, D3DTEXF_POINT);
        m_device->SetSamplerState(i, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
        m_device->SetSamplerState(i, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
        m_device->SetSamplerState(i, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        m_device->SetSamplerState(i, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        m_device->SetSamplerState(i, D3DSAMP_MAXMIPLEVEL, 0);
        m_device->SetSamplerState(i, D3DSAMP_SRGBTEXTURE, FALSE);
      }
      const auto& grid = m_scene.grid;
      const auto position = *reinterpret_cast<const VrVector3*>(uintptr_t(camera) + VrGame::ObjectWorldTranslation);
      const auto eye = volume ? grid.local(position) : VrVector3{};
      float step = 1.0f / float(m_size);
      // Furthest possible receiver in the volume. A conservative sphere
      // bounds view Z for every angle, including asymmetric eye frusta.
      float maxZ=m_fade.end+std::abs(position.x-m_centre.x)
        +std::abs(position.y-m_centre.y)+std::abs(position.z-m_centre.z)+2.f;
      bool distant=volume && m_farReady;
      const auto& coarse=m_farScene.grid;
      auto farEye=distant ? coarse.local(position) : VrVector3{};
      if (volume && !distant && m_options.index[VrGraphics::Mode]==1) {
        float half=grid.side*.5f;
        float x=half+std::abs(eye.x-half), y=half+std::abs(eye.y-half), z=half+std::abs(eye.z-half);
        maxZ=std::min(maxZ,grid.pitch*std::sqrt(x*x+y*y+z*z)+2.f);
      }
      const float rw=std::abs(projection.width), rh=std::abs(projection.height);
      const float aoPixel=std::max(rw,rh)*step;
      const float sx=std::clamp(std::floor(.5f*step*m_width+.5f),1.f,2.f)/m_width;
      const float sy=std::clamp(std::floor(.5f*step*m_height+.5f),1.f,2.f)/m_height;
      const auto& v = view.view;
      const float constants[] = {
        projection.left, projection.top, projection.width, projection.height,
        projection.offset, projection.scale, vrGameDepthClear(), volume ? grid.pitch : 1.f,
        1.0f/float(m_width), 1.0f/float(m_height), step, step,
        0,0,0,0,
        eye.x,eye.y,eye.z,volume ? 1.f/grid.side : 1.f,
        v[0],v[1],v[2],std::clamp(1.25f*aoPixel,.003f,.006f),
        v[4],v[5],v[6],aoPixel,
        v[8],v[9],v[10],std::max(rw/m_width,rh/m_height),
        m_fade.start, m_fade.end, useAO ? m_options.strength() : 0.f, volume ? float(m_options.index[VrGraphics::Mode]) : 2.f,
        position.x-m_centre.x, position.y-m_centre.y, position.z-m_centre.z, maxZ
      };
      if (FAILED(m_device->SetPixelShaderConstantF(0, constants, 10))) return false;
      if (useAO) {
        // Keep the coarse volume separate from the three sunlight samplers.
        float cascade[] = {farEye.x,farEye.y,farEye.z,distant ? 1.f/coarse.pitch : 0.f,
          distant ? 1.f/coarse.side : 0.f, distant ? grid.blendEnd() : 1.f,sx,sy};
        if (FAILED(m_device->SetPixelShaderConstantF(23,cascade,2))) return false;
        for (DWORD slot : {2u,6u}) {
          if (!volume || (slot==6 && !distant)) continue;
          for (auto address : {D3DSAMP_ADDRESSU,D3DSAMP_ADDRESSV,D3DSAMP_ADDRESSW})
            m_device->SetSamplerState(slot,address,D3DTADDRESS_CLAMP);
          m_device->SetSamplerState(slot,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);
          m_device->SetSamplerState(slot,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
          m_device->SetSamplerState(slot,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
          m_device->SetSamplerState(slot,D3DSAMP_SRGBTEXTURE,FALSE);
          m_device->SetSamplerState(slot,D3DSAMP_MAXMIPLEVEL,0);
        }
        if (FAILED(m_device->SetTexture(2, volume ? m_volume.ptr() : nullptr))
         || FAILED(m_device->SetTexture(6, distant ? m_farVolume.ptr() : nullptr))
         || !pass(m_surface[0].ptr(), nullptr, m_geometry.ptr(), m_size, m_size)) return false;
        if (volume) m_device->SetTexture(2, nullptr);
        if (distant) m_device->SetTexture(6, nullptr);
        for (unsigned i = 0; i < 2; ++i) {
          float axis[] = {i ? 0.0f : step, i ? step : 0.0f, 0, 0};
          if (FAILED(m_device->SetPixelShaderConstantF(3, axis, 1))
           || !pass(m_surface[1-i].ptr(), m_ao[i].ptr(), m_filter.ptr(), m_size, m_size)) return false;
        }
      }
      float sunFade[]={m_sunFade.start,m_sunFade.end,0,0};
      if (FAILED(m_device->SetPixelShaderConstantF(25,sunFade,1))) return false;
      if (!m_sun.bind(m_device,position,m_sunSize,m_options.darkness())) return false;
      // Multiply RGB in place. Keep the game's HDR alpha untouched.
      m_device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
      m_device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
      m_device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
      m_device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_SRCCOLOR);
      return pass(rt[0].ptr(), m_ao[0].ptr(), m_composite.ptr(), m_width, m_height);
    };
    bool drawn = render();
    if (drawn) ++m_draws;
    m_device->SetTexture(0, nullptr);
    m_device->SetTexture(1, nullptr);
    for (DWORD i = 0; i < 4; ++i) if (rt[i]) m_device->SetRenderTarget(i, rt[i].ptr());
    m_device->SetDepthStencilSurface(ds.ptr());
    if (FAILED(m_state->Apply()) || !drawn) {
      Logger::warn("VR: world AO disabled after failed draw or state restore");
      m_size = 0;
    }
  }
}
