#include "test.h"

#include "../vr_turn_input.h"

using namespace dxvk;

namespace {

  constexpr float StepRadians = 30.0f * 0.017453293f;

}


TEST_CASE(snap_turn_fires_once_per_push) {
  VrTurnInput turn = VrTurnInput(VrTurnConfig());

  CHECK_NEAR(turn.update(0.0f, 0.01f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(0.9f, 0.01f), StepRadians, 1e-6);

  // Held: no second step
  CHECK_NEAR(turn.update(1.0f, 0.01f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(0.5f, 0.01f), 0.0f, 1e-6);

  // Released, then pushed left
  CHECK_NEAR(turn.update(0.1f, 0.01f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(-0.8f, 0.01f), -StepRadians, 1e-6);
}


TEST_CASE(snap_turn_waits_for_release_after_reset) {
  VrTurnInput turn = VrTurnInput(VrTurnConfig());
  turn.update(0.0f, 0.01f);
  turn.reset();

  CHECK_NEAR(turn.update(0.9f, 0.01f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(0.0f, 0.06f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(0.0f, 0.06f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(0.9f, 0.01f), StepRadians, 1e-6);
}


TEST_CASE(snap_turn_ignores_a_centred_sample_after_reset) {
  VrTurnInput turn = VrTurnInput(VrTurnConfig());
  turn.update(0.0f, 0.01f);
  turn.reset();

  // A lock pick twisted to the left when the lock opens, and the first
  // samples of the game's actions centred while the stick is still held
  CHECK_NEAR(turn.update(-1.0f, 0.008f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update( 0.0f, 0.008f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update( 0.0f, 0.008f), 0.0f, 1e-6);

  for (int i = 0; i < 30; i++)
    CHECK_NEAR(turn.update(-1.0f, 0.008f), 0.0f, 1e-6);

  // Released for a moment, then pushed again: the push was only a release
  // short of the time, so it waits for a real one
  CHECK_NEAR(turn.update( 0.0f, 0.05f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(-1.0f, 0.008f), 0.0f, 1e-6);

  for (int i = 0; i < 15; i++)
    CHECK_NEAR(turn.update(0.1f, 0.008f), 0.0f, 1e-6);

  CHECK_NEAR(turn.update(-1.0f, 0.008f), -StepRadians, 1e-6);
}


TEST_CASE(snap_turn_rearms_after_one_centred_sample_without_reset) {
  VrTurnInput turn = VrTurnInput(VrTurnConfig());

  CHECK_NEAR(turn.update(0.0f, 0.008f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(0.9f, 0.008f), StepRadians, 1e-6);
  CHECK_NEAR(turn.update(0.0f, 0.008f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(0.9f, 0.008f), StepRadians, 1e-6);
}


TEST_CASE(smooth_turn_scales_with_deflection_and_time) {
  VrTurnConfig config;
  config.smooth      = true;
  config.smoothSpeed = 90.0f;
  VrTurnInput turn(config);

  CHECK_NEAR(turn.update(0.1f, 1.0f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(1.0f, 0.5f), 45.0f * 0.017453293f, 1e-5);
  CHECK_NEAR(turn.update(-1.0f, 1.0f), -90.0f * 0.017453293f, 1e-5);
  CHECK(turn.update(0.5f, 1.0f) > 0.0f);
  CHECK(turn.update(0.5f, 1.0f) < 90.0f * 0.017453293f);
}


TEST_CASE(switching_to_smooth_turn_takes_effect_at_once) {
  VrTurnInput turn = VrTurnInput(VrTurnConfig());
  turn.update(0.0f, 0.01f);

  VrTurnConfig config;
  config.smooth = true;
  turn.setConfig(config);
  CHECK(turn.update(1.0f, 1.0f) > StepRadians);
  CHECK(turn.update(1.0f, 0.01f) > 0.0f);

  config.smooth = false;
  turn.setConfig(config);
  CHECK_NEAR(turn.update(1.0f, 0.01f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(0.0f, 0.01f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(1.0f, 0.01f), StepRadians, 1e-6);
}


TEST_CASE(smooth_turn_speed_can_change_while_turning) {
  VrTurnConfig config;
  config.smooth      = true;
  config.smoothSpeed = 60.0f;
  VrTurnInput turn(config);

  CHECK_NEAR(turn.update(1.0f, 1.0f), 60.0f * 0.017453293f, 1e-5);

  config.smoothSpeed = 240.0f;
  turn.setConfig(config);
  CHECK_NEAR(turn.update(1.0f, 1.0f), 240.0f * 0.017453293f, 1e-5);
}


TEST_CASE(smooth_turn_waits_for_release_after_reset) {
  VrTurnConfig config;
  config.smooth = true;
  VrTurnInput turn(config);
  turn.reset();

  // Still held from a menu, such as a lock pick twisted to the left, with
  // one centred sample
  CHECK_NEAR(turn.update(-1.0f, 1.0f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(0.1f, 0.01f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(-1.0f, 1.0f), 0.0f, 1e-6);

  // Released long enough
  CHECK_NEAR(turn.update(0.1f, 0.2f), 0.0f, 1e-6);
  CHECK(turn.update(-1.0f, 1.0f) < 0.0f);
}


TEST_CASE(dialogue_turns_only_with_a_push_mostly_sideways) {
  CHECK_NEAR(vrDialogueTurnStick(-0.9f, 0.2f), -0.9f, 1e-6);
  CHECK_NEAR(vrDialogueTurnStick( 0.8f, -0.5f), 0.8f, 1e-6);
  CHECK_NEAR(vrDialogueTurnStick( 0.3f, 0.9f), 0.0f, 1e-6);
  CHECK_NEAR(vrDialogueTurnStick( 0.0f, 0.0f), 0.0f, 1e-6);
}


TEST_CASE(dialogue_snap_turns_again_after_the_stick_comes_back) {
  VrTurnInput turn = VrTurnInput(VrTurnConfig());

  // A centred stick re-arms the snap turn: in a dialogue it reads as zero,
  // and the next sideways push turns again
  CHECK_NEAR(turn.update(vrDialogueTurnStick(0.0f, 0.0f), 0.008f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(vrDialogueTurnStick(-1.0f, 0.1f), 0.008f), -StepRadians, 1e-6);
  CHECK_NEAR(turn.update(vrDialogueTurnStick(0.0f, 0.0f), 0.008f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(vrDialogueTurnStick(0.1f, -1.0f), 0.008f), 0.0f, 1e-6);
  CHECK_NEAR(turn.update(vrDialogueTurnStick(-1.0f, 0.1f), 0.008f), -StepRadians, 1e-6);
}
