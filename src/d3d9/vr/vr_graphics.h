#pragma once
#include "vr_types.h"
#include <algorithm>
#include <array>

namespace dxvk {
  struct VrGraphics {
    enum Key : unsigned { Output, Ao, Mode, Strength, AoDistance, Sun, Darkness, SunDistance, Actors, Count };
    struct Entry {
      const char* ini;
      const char* label;
      unsigned initial;
      unsigned count;
      const char* names[7];
    };
    static constexpr Entry entries[Count] = {
      {"OutputResolution","Output Resolution",4,7,{"50%","65%","80%","90%","100%","110%","125%"}},
      {"AOQuality","AO quality",0,5,{"Launcher","Off","512","1024","2048"}},
      {"AOMode","AO source",0,3,{"Hybrid","Geometry","Screen"}},
      {"AOStrength","AO strength",3,6,{"0.5x","1x","2x","3x","4x","5x"}},
      {"AODistance","AO distance",0,6,{"Launcher","50%","75%","150%","200%","300%"}},
      {"SunQuality","Sun shadows",0,5,{"Launcher","Off","512","1024","2048"}},
      {"SunDarkness","Sun shadow strength",2,6,{"15%","30%","42%","55%","70%","85%"}},
      {"ShadowDistance","Sun distance",0,6,{"Launcher","50%","75%","150%","200%","300%"}},
      {"ActorShadows","NPC shadows",0,6,{"Default","Off","1","2","4","6"}}
    };
    std::array<unsigned,Count> index={};
    VrGraphics() {
      for (unsigned i=0;i<Count;i++) index[i]=entries[i].initial;
    }
    unsigned quality(Key k,unsigned launcher) const {
      constexpr unsigned sizes[]={0,0,512,1024,2048};
      return index[k] ? sizes[index[k]] : launcher;
    }
    int actors() const {
      constexpr int values[]={-1,0,1,2,4,6};
      return values[index[Actors]];
    }
    float strength() const {
      constexpr float values[]={.5f,1,2,3,4,5};
      return values[index[Strength]];
    }
    float darkness() const {
      constexpr float values[]={.15f,.30f,.42f,.55f,.70f,.85f};
      return values[index[Darkness]];
    }
    float distance(Key key) const {
      constexpr float values[]={1,.5f,.75f,1.5f,2,3};
      return values[index[key]];
    }
    VrExtent output(VrExtent base, VrExtent limit={}) const {
      constexpr unsigned steps[]={50,65,80,90,100,110,125};
      if (!base.width || !base.height) return {};
      double scale=steps[index[Output]]*.01;
      if (limit.width) scale=std::min(scale,double(limit.width)/base.width);
      if (limit.height) scale=std::min(scale,double(limit.height)/base.height);
      auto axis=[&](unsigned n) {return std::max(1u,unsigned(n*scale+.5));};
      return {axis(base.width),axis(base.height)};
    }
    // Use the actual accepted headset size, including any runtime clamp.
    // The game can have a wider canvas to preserve its interface aspect.
    static VrExtent scene(VrExtent base,VrExtent recommended,VrExtent accepted) {
      if (!recommended.width || !recommended.height || !accepted.width || !accepted.height) return base;
      auto axis=[](unsigned n,unsigned a,unsigned b) {
        return std::max(1u,unsigned((uint64_t(n)*a+b/2)/b));
      };
      return {axis(base.width,accepted.width,recommended.width),
              axis(base.height,accepted.height,recommended.height)};
    }
  };
}
