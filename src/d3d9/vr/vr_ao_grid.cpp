#include "vr_ao_grid.h"
#include <algorithm>
#include <cmath>

namespace dxvk {

  VrAoRange VrAoRange::fromShadows(float start, float range) {
    if (!std::isfinite(start) || start < 0.f) start = 200.f;
    if (!std::isfinite(range) || range < 0.f) range = 200.f;
    return {start, start + range};
  }

  bool VrAoGrid::begin(VrVector3 eye, int resolution, float farEnd, bool clear) {
    // About 6.4 m across. Move the window in eight-cell increments.
    int n = resolution <= 512 ? 80 : resolution <= 1024 ? 112 : 144;
    // Separate coarse cascade. Reserve 4 cells for snapping, 3 for travel
    // and 5 for filtering. Changing pitch invalidates cached cell indices.
    float oldPitch = pitch;
    pitch = 448.f / n;
    if (farEnd > 0) pitch = std::max(pitch, farEnd / (n*.5f - 12.f));
    auto snap = [&](float x) { return (std::floor(x / (8*pitch) + .5f)*8 - n/2)*pitch; };
    VrVector3 base = {snap(eye.x), snap(eye.y), snap(eye.z)};
    bool moved = pitch != oldPitch || n != side || base.x != origin.x || base.y != origin.y || base.z != origin.z;
    origin = base;
    side = n;
    if (clear) { occupied=0; density.assign(n*n*n, 0); }
    return moved;
  }

  VrVector3 VrAoGrid::local(VrVector3 p) const {
    return {(p.x-origin.x)/pitch, (p.y-origin.y)/pitch, (p.z-origin.z)/pitch};
  }

  bool VrAoGrid::overlaps(VrVector3 centre, float radius) const {
    auto p = local(centre);
    float r = radius/pitch;
    return p.x >= -r && p.x <= side+r && p.y >= -r && p.y <= side+r && p.z >= -r && p.z <= side+r;
  }

  void VrAoGrid::rebase(Cells& cells, VrVector3 oldOrigin) const {
    auto offset = local(oldOrigin);
    if (!overlaps(oldOrigin, pitch*side)) {
      cells.clear();
      return;
    }
    int dx=int(std::round(offset.x)), dy=int(std::round(offset.y)), dz=int(std::round(offset.z));
    size_t kept=0;
    for (int i : cells) {
      int x=i%side+dx, y=(i/side)%side+dy, z=i/(side*side)+dz;
      if (x>=0 && x<side && y>=0 && y<side && z>=0 && z<side)
        cells[kept++]=index(x,y,z);
    }
    cells.resize(kept);
  }

  void VrAoGrid::stamp(const Cells& cells) {
    for (auto i : cells)
      if (i < density.size()) {
        occupied += density[i]==0;
        density[i] = 255;
      }
  }

  void VrAoGrid::limb(VrVector3 start, VrVector3 end, float radius) {
    float x=end.x-start.x, y=end.y-start.y, z=end.z-start.z;
    float length=std::sqrt(x*x+y*y+z*z);
    if (!(length>0 && length<=36 && radius>=1)) return;
    int steps=int(std::ceil(length/radius));
    for (int i=1;i<steps;++i) {
      float t=float(i)/steps;
      sphere({start.x+t*x,start.y+t*y,start.z+t*z},radius);
    }
  }

  void VrAoGrid::sphere(VrVector3 centre, float radius) {
    if (!(radius > 0 && radius <= 32) || !overlaps(centre, radius)) return;
    auto p = local(centre);
    float r = radius/pitch;
    auto start = [r](float a) { return std::max(0, int(a-r-1)); };
    for (int z = start(p.z); z < side && z <= p.z+r; ++z)
      for (int y = start(p.y); y < side && y <= p.y+r; ++y)
        for (int x = start(p.x); x < side && x <= p.x+r; ++x) {
          float dx=x+.5f-p.x, dy=y+.5f-p.y, dz=z+.5f-p.z;
          float d = std::sqrt(dx*dx+dy*dy+dz*dz);
          auto& v = density[index(x,y,z)];
          auto value=uint8_t(255*std::clamp(r+.5f-d, 0.f, 1.f));
          occupied += !v && value;
          v = std::max(v, value);
        }
  }

  // Rasterize the dominant projection, including vertical and sloping walls.
  // Never fill a mesh's bounding volume: doorways and open frames stay empty.
  void VrAoGrid::triangle(VrVector3 a, VrVector3 b, VrVector3 c, Cells& cells) const {
    a=local(a); b=local(b); c=local(c);
    float p[3]={a.x,a.y,a.z}, q[3]={b.x,b.y,b.z}, r[3]={c.x,c.y,c.z};
    float u[3], v[3], area[3];
    for (int k=0; k<3; ++k) {
      if (!(std::abs(p[k]) < 1e6f && std::abs(q[k]) < 1e6f && std::abs(r[k]) < 1e6f)
       || std::max({p[k],q[k],r[k]}) < 0 || std::min({p[k],q[k],r[k]}) >= side) return;
      u[k]=q[k]-p[k]; v[k]=r[k]-p[k];
    }
    int z=0;
    for (int k=0; k<3; ++k) {
      int i=(k+1)%3, j=(k+2)%3;
      area[k]=u[i]*v[j]-u[j]*v[i];
      if (std::abs(area[k])>std::abs(area[z])) z=k;
    }
    if (std::abs(area[z]) < 1e-7f) return;
    int x=(z+1)%3, y=(z+2)%3;
    auto lo=[&](int k){ return std::max(0,int(std::min({p[k],q[k],r[k]}))); };
    auto hi=[&](int k){ return std::min(side-1,int(std::max({p[k],q[k],r[k]}))); };
    int xyz[3];
    float inv=1.f/area[z];
    auto before=cells.size();
    for (int j=lo(y); j<=hi(y); ++j)
      for (int i=lo(x); i<=hi(x); ++i) {
        float dx=i+.5f-p[x], dy=j+.5f-p[y];
        float s=(dx*v[y]-dy*v[x])*inv, t=(dy*u[x]-dx*u[y])*inv;
        if (s<0 || t<0 || s+t>1) continue;
        float h=p[z]+s*u[z]+t*v[z];
        if (h<0 || h>=side) continue;
        xyz[x]=i; xyz[y]=j; xyz[z]=int(h);
        cells.push_back(index(xyz[0],xyz[1],xyz[2]));
      }
    if (cells.size()==before) {
      for (int k=0; k<3; ++k) {
        float h=(p[k]+q[k]+r[k])/3;
        if (h<0 || h>=side) return;
        xyz[k]=int(h);
      }
      cells.push_back(index(xyz[0],xyz[1],xyz[2]));
    }
  }
}
