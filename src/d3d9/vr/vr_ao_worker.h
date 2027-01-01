#pragma once
#include "vr_ao_grid.h"
#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <utility>
#include <chrono>

namespace dxvk {

  // One bounded mailbox per cascade. Only the producer reads game objects.
  // Never wait on an unfinished frame. Cache entries live until take().
  struct VrAoShape {
    VrAoGrid::Cells cells;
    std::vector<VrVector3> triangles;
    bool clipped = false, refresh = false;
  };

  struct VrAoBatch {
    struct Bone { VrVector3 joint, parent; float radius, link; };
    VrAoGrid grid;
    VrVector3 oldOrigin = {};
    bool moved = false;
    std::vector<VrAoShape*> shapes;
    std::vector<Bone> bones;
    size_t filled = 0;
    bool changed = true;

    // A snapshot can reuse the published volume only when every stamp
    // survived the scan and there are no old or new actor stamps.
    bool canReuse(bool reset, bool hadActors, unsigned decodedTriangles,
                  size_t previousShapes) const {
      return !reset && !moved && !hadActors && bones.empty()
          && !decodedTriangles && shapes.size()==previousShapes;
    }

    void run(const std::vector<uint8_t>& last) {
      auto n=grid.side;
      grid.occupied=0;
      grid.density.assign(n*n*n,0);
      for (auto shape : shapes) {
        auto& cells=shape->cells;
        auto& points=shape->triangles;
        if (!points.empty()) {
          cells.clear();
          for (size_t i=0;i+2<points.size() && cells.size()<131072;i+=3)
            grid.triangle(points[i],points[i+1],points[i+2],cells);
          std::sort(cells.begin(),cells.end());
          cells.erase(std::unique(cells.begin(),cells.end()),cells.end());
          std::vector<VrVector3>().swap(points);
          shape->refresh=false;
        } else if (moved) {
          size_t old=cells.size();
          grid.rebase(cells,oldOrigin);
          shape->refresh |= shape->clipped || cells.size()!=old;
        }
        grid.stamp(cells);
      }
      for (auto b : bones) {
        grid.sphere(b.joint,b.radius);
        if (b.link>0) grid.limb(b.parent,b.joint,b.link);
      }
      changed=grid.density!=last;
      filled=grid.occupied;
    }
  };

  class VrAoWorker {
    std::mutex lock;
    std::condition_variable cv;
    bool queued=false, finished=false, stopping=false;
    const std::vector<uint8_t>* last=nullptr;
    std::thread thread;

    void loop() {
      std::unique_lock<std::mutex> guard(lock);
      for (;;) {
        cv.wait(guard,[this]{return queued || stopping;});
        if (stopping) return;
        queued=false;
        guard.unlock();
        job.run(*last);
        guard.lock();
        finished=true;
      }
    }

  public:
    VrAoBatch job;
    ~VrAoWorker() {
      if (!thread.joinable()) return;
      {
        std::lock_guard<std::mutex> guard(lock);
        stopping=true;
      }
      cv.notify_one();
      thread.join();
    }
    void submit(const VrAoGrid& visible) {
      if (!thread.joinable()) thread=std::thread([this]{loop();});
      {
        std::lock_guard<std::mutex> guard(lock);
        last=&visible.density;
        queued=true;
      }
      cv.notify_one();
    }
    bool take() {
      std::lock_guard<std::mutex> guard(lock);
      if (!finished) return false;
      finished=false;
      return true;
    }
  };
}
