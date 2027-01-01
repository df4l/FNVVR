#pragma once
#include "vr_types.h"
#include <algorithm>
#include <cmath>

namespace dxvk {
  // Orthographic light camera. Rows map absolute game positions to D3D clip space.
  struct VrSunMap {
    static constexpr float radii[3]={.16f,.46f,1.18f};
    static constexpr float splits[3]={.12f,.36f,1.f};
    float row[3][4] = {};
    VrVector3 centre, light;
    float radius = 0, reach = 0, texel = 0;

    static float dot3(VrVector3 a, VrVector3 b) {
      return a.x*b.x+a.y*b.y+a.z*b.z;
    }
    static VrVector3 cross3(VrVector3 a, VrVector3 b) {
      return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
    }
    static VrVector3 unit(VrVector3 a) {
      float d = std::sqrt(dot3(a,a));
      if (!std::isfinite(d) || d<1.e-5f) return {};
      return {a.x/d,a.y/d,a.z/d};
    }
    static float project(const float* r, VrVector3 p) {
      return r[0]*p.x+r[1]*p.y+r[2]*p.z+r[3];
    }
    void setup(VrVector3 head, VrVector3 sun, float extent, unsigned size) {
      centre=head;
      light=unit(sun);
      radius=extent;
      reach=std::max(4096.f,2.f*radius);
      texel=2.f*radius/size;
      VrVector3 x=unit(cross3({0,1,0},light));
      VrVector3 y=cross3(light,x);
      auto axis = [&](int i,VrVector3 a) {
        row[i][0]=a.x/radius;
        row[i][1]=a.y/radius;
        row[i][2]=a.z/radius;
        row[i][3]=-std::round(dot3(a,head)/texel)*texel/radius;
      };
      axis(0,x);
      axis(1,y);
      row[2][0]=-light.x/(2*reach);
      row[2][1]=-light.y/(2*reach);
      row[2][2]=-light.z/(2*reach);
      row[2][3]=.5f+dot3(light,head)/(2*reach);
    }
    bool overlaps(VrVector3 p, float r) const {
      return std::abs(project(row[0],p))<=1+r/radius
          && std::abs(project(row[1],p))<=1+r/radius
          && std::abs(project(row[2],p)-.5f)<=.5f+r/(2*reach);
    }
    bool stale(VrVector3 head, VrVector3 sun, float extent) const {
      VrVector3 d={head.x-centre.x,head.y-centre.y,head.z-centre.z};
      return radius!=extent || dot3(d,d)>.0064f*extent*extent || dot3(light,sun)<.999998f;
    }
  };
}
