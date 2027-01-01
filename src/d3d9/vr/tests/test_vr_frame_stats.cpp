#include "test.h"

#include "../vr_frame_stats.h"

using namespace dxvk;

namespace {

  constexpr double PeriodMs = 1000.0 / 90.0;

  VrFrameCycle cycle(double intervalMs, double renderMs) {
    VrFrameCycle result = { };
    result[uint32_t(VrFrameStep::Interval)] = intervalMs;
    result[uint32_t(VrFrameStep::Render)]   = renderMs;
    return result;
  }

}

TEST_CASE(frameStatsFillsTheWindow) {
  VrFrameStats stats(3, PeriodMs);

  CHECK(!stats.add(cycle(PeriodMs, 4.0)));
  CHECK(!stats.add(cycle(PeriodMs, 6.0)));
  CHECK(stats.add(cycle(PeriodMs, 8.0)));
  CHECK(stats.frames() == 3);

  // A full window ignores further frames until it is reset
  CHECK(stats.add(cycle(PeriodMs, 100.0)));
  CHECK(stats.frames() == 3);
  CHECK_NEAR(stats.average(VrFrameStep::Render), 6.0, 1e-9);
  CHECK_NEAR(stats.step(VrFrameStep::Render).max, 8.0, 1e-9);
  CHECK_NEAR(stats.seconds(), 3.0 * PeriodMs / 1000.0, 1e-9);

  stats.reset();
  CHECK(stats.frames() == 0);
  CHECK(stats.lateFrames() == 0);
  CHECK_NEAR(stats.average(VrFrameStep::Render), 0.0, 1e-9);
}

TEST_CASE(frameStatsCountsLateFrames) {
  VrFrameStats stats(4, PeriodMs);

  // Two vsyncs, slightly early, and one vsync with some jitter
  stats.add(cycle(2.0 * PeriodMs - 0.5, 0.0));
  stats.add(cycle(PeriodMs + 1.0, 0.0));
  stats.add(cycle(2.0 * PeriodMs + 0.5, 0.0));
  stats.add(cycle(PeriodMs - 1.0, 0.0));

  CHECK(stats.lateFrames() == 2);
}

TEST_CASE(frameStatsCountsBusyFrames) {
  VrFrameStats stats(3, PeriodMs);

  // Busy for less than a period then waiting, busy for longer than a
  // period with no wait, and late only because of the wait
  VrFrameCycle cycles[3] = { cycle(PeriodMs, 8.0), cycle(2.0 * PeriodMs, 12.0), cycle(2.0 * PeriodMs, 4.0) };
  cycles[0][uint32_t(VrFrameStep::Wait)] = PeriodMs - 8.0;
  cycles[2][uint32_t(VrFrameStep::Wait)] = 2.0 * PeriodMs - 4.0;

  for (const VrFrameCycle& c : cycles)
    stats.add(c);

  CHECK(stats.lateFrames() == 2);
  CHECK(stats.busyFrames() == 1);

  stats.reset();
  CHECK(stats.busyFrames() == 0);
}

TEST_CASE(frameStatsNeedsOneFrame) {
  VrFrameStats stats(0, PeriodMs);
  CHECK(stats.add(cycle(PeriodMs, 0.0)));
}

TEST_CASE(pacing_even_72hz) {
  VrFramePacing p;
  const double t=1000.0/72;
  for (int i=0;i<720;++i) p.add(t,t,t,cycle(t,5));
  CHECK(p.submitted.count==720);
  CHECK_NEAR(p.submitted.percentile(99),13.9,.001);
  CHECK(!p.alternating && !p.offTarget && !p.longFrames && !p.scheduleGaps);
}

TEST_CASE(pacing_uneven_despite_target_average) {
  VrFramePacing p;
  const double t=1000.0/72;
  for (int i=0;i<720;++i) p.add(t,t,t,cycle(t+(i%2 ? 3 : -3),6));
  CHECK(p.alternating==719 && p.offTarget==720);
  CHECK_NEAR(p.errorSum/720,3,.001);
  CHECK_NEAR(p.wake.percentile(99),13.9,.001);
  CHECK_NEAR(p.submitted.percentile(99),16.9,.001);
  CHECK(!p.longFrames && !p.scheduleGaps);
}

TEST_CASE(pacing_spike_records_one_cycle_and_separate_prediction) {
  VrFramePacing p;
  p.add(10,10,10,cycle(12,9));
  p.add(10,20,20,cycle(20,7));
  auto worst=cycle(1200,4);
  worst[uint32_t(VrFrameStep::After)]=1196;
  p.add(10,10,10,worst);
  p.add(10,10,10,cycle(10,4));
  p.add(10,10,10,cycle(16,6));
  CHECK(p.worstIndex==3 && p.worst==worst);
  CHECK(p.stalls==1 && p.longFrames==3 && p.longestRun==2);
  CHECK(p.scheduleGaps==1 && p.worstPrediction==10);
  CHECK(p.submitted.maximum==1200 && p.submitted.percentile(99)==200);
}

TEST_CASE(pacing_percentiles_invalid_samples_and_refresh_change) {
  VrFramePacing p;
  for (int i=1;i<=100;++i) p.add(10,10,10,cycle(i,1));
  p.add(10,10,0,cycle(200,1));
  CHECK(p.submitted.count==100);
  CHECK(p.submitted.percentile(50)==50 && p.submitted.percentile(95)==95);
  CHECK(p.submitted.percentile(99)==99);
  p.add(12,12,12,cycle(12,3));
  CHECK(p.submitted.count==1 && p.worstIndex==1 && !p.offTarget);
}
