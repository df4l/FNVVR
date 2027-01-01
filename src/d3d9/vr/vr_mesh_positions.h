#pragma once
#include "vr_types.h"
#include <vector>
#include <cstring>
#include <cmath>

namespace dxvk {
  // Standard unskinned stream zero begins with a float3. Reject an
  // incompatible layout rather than casting shadows from corrupt positions.
  inline bool vrUnpackPositions(const uint8_t* src,unsigned count,unsigned stride,
      VrVector3 centre,float radius,std::vector<VrVector3>& out) {
    if (!src || count<3 || stride<sizeof(VrVector3) || !(radius>0)) return false;
    float limit=radius*1.05f+.1f;
    out.resize(count);
    bool distinct=false;
    for (unsigned i=0;i<count;++i) {
      auto& v=out[i];
      std::memcpy(&v,src+size_t(i)*stride,sizeof(v));
      float x=v.x-centre.x,y=v.y-centre.y,z=v.z-centre.z;
      if (!(x*x+y*y+z*z<=limit*limit)) return false;
      distinct|=v.x!=out[0].x || v.y!=out[0].y || v.z!=out[0].z;
    }
    return distinct;
  }
}
