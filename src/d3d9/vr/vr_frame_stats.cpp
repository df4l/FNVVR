#include <algorithm>
#include <cmath>

#include "vr_frame_stats.h"

namespace dxvk {

  VrFrameStats::VrFrameStats(uint32_t windowFrames, double periodMs)
  : m_windowFrames(std::max(windowFrames, 1u)), m_periodMs(periodMs) { }


  bool VrFrameStats::add(const VrFrameCycle& cycle) {
    if (m_frames >= m_windowFrames)
      return true;

    for (uint32_t i = 0; i < VrFrameStepCount; i++) {
      m_steps[i].sum += cycle[i];
      m_steps[i].max  = std::max(m_steps[i].max, cycle[i]);
    }

    double interval = cycle[uint32_t(VrFrameStep::Interval)];

    if (interval >= m_periodMs * 1.5)
      m_late++;

    if (interval - cycle[uint32_t(VrFrameStep::Wait)] > m_periodMs)
      m_busy++;

    return ++m_frames >= m_windowFrames;
  }


  void VrFrameStats::reset() {
    m_frames = 0;
    m_late   = 0;
    m_busy   = 0;
    m_steps  = { };
  }


  double VrFrameStats::average(VrFrameStep step) const {
    return m_frames ? m_steps[uint32_t(step)].sum / double(m_frames) : 0.0;
  }

  void VrFramePacing::Distribution::add(double ms) {
    ++bins[uint32_t(std::clamp(ms * 10.0 + 0.5, 0.0, 2000.0))];
    maximum = std::max(maximum, ms);
    ++count;
  }

  double VrFramePacing::Distribution::percentile(unsigned percent) const {
    if (!count) return 0;
    uint32_t rank = (count * std::clamp(percent, 1u, 100u) + 99) / 100;
    for (uint32_t i=0; i<bins.size(); ++i) {
      if (rank <= bins[i]) return i * .1;
      rank -= bins[i];
    }
    return 0;
  }

  void VrFramePacing::add(double budget, double wakeMs, double predictedMs, const VrFrameCycle& cycle) {
    double ms = cycle[uint32_t(VrFrameStep::Interval)];
    if (!(budget>0 && ms>0 && wakeMs>0 && predictedMs>0)
        || !std::isfinite(budget+ms+wakeMs+predictedMs)) return;
    if (period && std::abs(period-budget) > .01) *this = {};
    period = budget;
    wake.add(wakeMs);
    if (ms > submitted.maximum) {
      worst = cycle;
      worstIndex = submitted.count+1;
      worstPrediction = predictedMs;
    }
    submitted.add(ms);
    double error = ms-budget;
    errorSum += std::abs(error);
    if (std::abs(error) >= 1.0) {
      ++offTarget;
      if (std::abs(previousError) >= 1.0 && previousError*error < 0)
        ++alternating;
    }
    previousError = error;
    if (ms >= budget*1.5) {
      ++longFrames;
      longestRun = std::max(longestRun, ++run);
    } else {
      run = 0;
    }
    if (ms >= 100.0) ++stalls;
    if (predictedMs >= budget*1.5) ++scheduleGaps;
  }

}
