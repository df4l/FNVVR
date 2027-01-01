#include "test.h"

#include "../vr_game_timer_step.h"

using namespace dxvk;

TEST_CASE(gameTimerStepFollowsTheRealInterval) {
  CHECK_NEAR(vrGameTimerStepMs(13.89), 13.89, 1e-9);
  CHECK_NEAR(vrGameTimerStepMs(11.11), 11.11, 1e-9);
}

TEST_CASE(gameTimerStepKeepsTheGamesLimits) {
  CHECK_NEAR(vrGameTimerStepMs(0.0), VrGameTimerMinStepMs, 1e-9);
  CHECK_NEAR(vrGameTimerStepMs(-5.0), VrGameTimerMinStepMs, 1e-9);
  CHECK_NEAR(vrGameTimerStepMs(2500.0), VrGameTimerMaxStepMs, 1e-9);
}

TEST_CASE(havokStepIsTheFrameWhenFasterThanTheSetting) {
  CHECK_NEAR(vrHavokMaxStep(11.11, 1.0f / 60.0f), 0.01111f, 1e-6);
  CHECK_NEAR(vrHavokMaxStep(13.89, 1.0f / 60.0f), 0.01389f, 1e-6);
}

TEST_CASE(havokStepKeepsTheSettingWhenSlower) {
  CHECK_NEAR(vrHavokMaxStep(25.0, 1.0f / 60.0f), 1.0f / 60.0f, 1e-7);
  CHECK_NEAR(vrHavokMaxStep(16.0, 0.01f), 0.01f, 1e-7);
}

TEST_CASE(display_clock_smooths_alternating_work_without_losing_time) {
  VrDisplayClock clock;
  double elapsed=0, simulated=0;
  for (int i=0;i<720;++i) {
    double period=1000./72;
    double real=period+(i%2 ? 6. : -6.);
    clock.sample(period);
    double dt=clock.step(real);
    CHECK_NEAR(dt,period,.51);
    elapsed+=real;
    simulated+=dt;
  }
  CHECK_NEAR(simulated,elapsed,4.);
}

TEST_CASE(display_clock_drops_stale_samples_and_resets_after_stalls) {
  VrDisplayClock clock;
  clock.sample(13.89);
  clock.step(8.);
  clock.sample(11.11);
  CHECK_NEAR(clock.step(11.11),11.11,1e-6);
  CHECK_NEAR(clock.step(8.),8.,1e-6);
  clock.sample(13.89);
  CHECK_NEAR(clock.step(3500.),166.,1e-6);
  CHECK_NEAR(clock.debt,0.,1e-6);
  clock.sample(0.);
  CHECK_NEAR(clock.step(20.),20.,1e-6);
}

TEST_CASE(display_clock_catches_sustained_overload) {
  VrDisplayClock clock;
  double total=0;
  for (int i=0;i<720;++i) {
    clock.sample(1000./72);
    total+=clock.step(17.);
  }
  CHECK_NEAR(total,720.*17.,13.);
}
