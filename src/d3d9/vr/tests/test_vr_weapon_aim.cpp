#include <algorithm>
#include <cmath>

#include "test.h"

#include "../vr_weapon_aim.h"
#include "../vr_recoil.h"

using namespace dxvk;

namespace {

  constexpr float Pi = 3.14159265358979f;

  void checkVector(const VrVector3& v, float x, float y, float z) {
    CHECK_NEAR(v.x, x, 1e-4);
    CHECK_NEAR(v.y, y, 1e-4);
    CHECK_NEAR(v.z, z, 1e-4);
  }

  VrGameCameraPose northFacing(const VrVector3& position) {
    VrGameCameraPose pose;
    pose.forward  = { 0.0f, 1.0f, 0.0f };
    pose.up       = { 0.0f, 0.0f, 1.0f };
    pose.right    = { 1.0f, 0.0f, 0.0f };
    pose.position = position;
    return pose;
  }

  VrGameCameraPose eastFacing(const VrVector3& position) {
    VrGameCameraPose pose;
    pose.forward  = { 1.0f, 0.0f, 0.0f };
    pose.up       = { 0.0f, 0.0f, 1.0f };
    pose.right    = { 0.0f, -1.0f, 0.0f };
    pose.position = position;
    return pose;
  }

  VrVector3 apply(const VrGameTransform& t, const VrVector3& v) {
    return t.rotate * v + t.translate;
  }

  // The game's NiMatrix3::MakeXRotation, MakeYRotation and MakeZRotation
  VrGameRotation rotationX(float angle) {
    float c = std::cos(angle), s = std::sin(angle);
    VrGameRotation r;
    r.m[1][1] = c; r.m[1][2] = s;
    r.m[2][1] = -s; r.m[2][2] = c;
    return r;
  }

  VrGameRotation rotationY(float angle) {
    float c = std::cos(angle), s = std::sin(angle);
    VrGameRotation r;
    r.m[0][0] = c; r.m[0][2] = -s;
    r.m[2][0] = s; r.m[2][2] = c;
    return r;
  }

  VrGameRotation rotationZ(float angle) {
    float c = std::cos(angle), s = std::sin(angle);
    VrGameRotation r;
    r.m[0][0] = c; r.m[0][1] = s;
    r.m[1][0] = -s; r.m[1][1] = c;
    return r;
  }

}


TEST_CASE(camera_rotation_maps_local_axes_to_camera_axes) {
  VrGameRotation r = vrCameraRotation(eastFacing({ }));

  // The camera looks along its local +X, up is +Y and right is +Z
  checkVector(r * VrVector3 { 1.0f, 0.0f, 0.0f }, 1.0f, 0.0f, 0.0f);
  checkVector(r * VrVector3 { 0.0f, 1.0f, 0.0f }, 0.0f, 0.0f, 1.0f);
  checkVector(r * VrVector3 { 0.0f, 0.0f, 1.0f }, 0.0f, -1.0f, 0.0f);
}


TEST_CASE(rig_moves_weapon_onto_hand) {
  VrGameCameraPose camera = northFacing({ 0.0f, 0.0f, 120.0f });
  VrGameCameraPose hand   = northFacing({ 15.0f, 30.0f, 90.0f });
  VrVector3 weapon = { 8.0f, 20.0f, 110.0f };

  VrGameTransform rig = vrComputeRigToHand(camera, weapon, hand);
  checkVector(apply(rig, weapon), 15.0f, 30.0f, 90.0f);
}


TEST_CASE(rig_turns_with_hand_relative_to_camera) {
  // The game holds the weapon pointing north; the hand points east
  VrGameCameraPose camera = northFacing({ });
  VrGameCameraPose hand   = eastFacing({ 50.0f, 0.0f, 0.0f });
  VrVector3 weapon = { 0.0f, 10.0f, 0.0f };

  VrGameTransform rig = vrComputeRigToHand(camera, weapon, hand);

  // The barrel, along the camera's forward, now points east
  checkVector(rig.rotate * VrVector3 { 0.0f, 1.0f, 0.0f }, 1.0f, 0.0f, 0.0f);
  checkVector(apply(rig, weapon), 50.0f, 0.0f, 0.0f);

  // A muzzle further along the barrel stays in front of the hand
  checkVector(apply(rig, VrVector3 { 0.0f, 30.0f, 0.0f }), 70.0f, 0.0f, 0.0f);
}


TEST_CASE(rig_holding_weapon_undoes_its_animation) {
  VrGameCameraPose camera = northFacing({ });
  VrGameCameraPose hand   = eastFacing({ 50.0f, 0.0f, 0.0f });
  VrVector3 weapon = { 0.0f, 10.0f, 0.0f };

  // Held as the game first animated it: the same as following the camera
  VrGameRotation idle = rotationZ(0.3f);
  VrGameRotation held = vrComputeHeldRotation(camera, idle);
  VrGameTransform follow = vrComputeRigToHand(camera, weapon, hand);
  VrGameTransform hold   = vrComputeRigHoldingWeapon(idle, weapon, held, hand);

  for (uint32_t i = 0; i < 3; i++) {
    for (uint32_t j = 0; j < 3; j++)
      CHECK_NEAR(hold.rotate.m[i][j], follow.rotate.m[i][j], 1e-5);
  }

  checkVector(apply(hold, weapon), 50.0f, 0.0f, 0.0f);

  // The game raises the weapon to block: it stays as it was in the hand
  VrGameRotation raised = rotationX(0.8f) * idle;
  hold = vrComputeRigHoldingWeapon(raised, weapon, held, hand);
  VrGameRotation drawn = hold.rotate * raised;
  VrGameRotation expected = follow.rotate * idle;

  for (uint32_t i = 0; i < 3; i++) {
    for (uint32_t j = 0; j < 3; j++)
      CHECK_NEAR(drawn.m[i][j], expected.m[i][j], 1e-5);
  }

  checkVector(apply(hold, weapon), 50.0f, 0.0f, 0.0f);
}


TEST_CASE(rotation_angle_between_rotations) {
  CHECK_NEAR(vrRotationAngle(rotationZ(0.3f), rotationZ(0.3f)), 0.0f, 1e-3);
  CHECK_NEAR(vrRotationAngle(rotationZ(0.3f), rotationZ(0.8f)), 0.5f, 1e-4);
  CHECK_NEAR(vrRotationAngle(rotationX(0.2f) * rotationZ(0.3f), rotationZ(0.3f)), 0.2f, 1e-4);
  CHECK_NEAR(vrRotationAngle({ }, rotationY(Pi)), Pi, 1e-3);
}


TEST_CASE(held_rotation_waits_for_the_game_to_settle) {
  constexpr float Frame = 1.0f / 72.0f;
  VrHeldRotationSettle settle;

  // The game blends the weapon from the Pip-Boy pose to its idle pose
  float angle = 1.2f;

  while (angle > 0.0f) {
    CHECK(!settle.update(rotationZ(angle), Frame));
    angle -= 0.03f;
  }

  CHECK(!settle.settled());

  // Idle, with a slow sway well within the tolerance
  bool took = false;
  float time = 0.0f;

  for (uint32_t i = 0; i < 30 && !took; i++) {
    took = settle.update(rotationX(0.001f * float(i)), Frame);
    time += Frame;
  }

  CHECK(took);
  CHECK(settle.settled());
  CHECK(!settle.timedOut());
  CHECK(time >= VrHeldRotationSettle::SettleTime);
  CHECK(vrRotationAngle(settle.rotation(), { }) < VrHeldRotationSettle::Tolerance);

  // Taken once: blocking afterwards does not change it
  VrGameRotation taken = settle.rotation();
  CHECK(!settle.update(rotationX(0.8f), Frame));
  CHECK_NEAR(vrRotationAngle(settle.rotation(), taken), 0.0f, 1e-3);

  // A new weapon waits again
  settle.reset();
  CHECK(!settle.settled());
  CHECK(!settle.update(rotationZ(0.5f), Frame));
}


TEST_CASE(held_rotation_is_taken_if_the_game_keeps_animating) {
  constexpr float Frame = 1.0f / 72.0f;
  VrHeldRotationSettle settle;

  float angle = 0.0f;
  float time  = 0.0f;

  while (!settle.update(rotationZ(angle), Frame)) {
    angle += 0.1f;
    time  += Frame;
    CHECK(time < VrHeldRotationSettle::MaxWait + Frame);
  }

  CHECK(settle.timedOut());
  CHECK_NEAR(vrRotationAngle(settle.rotation(), rotationZ(angle)), 0.0f, 1e-3);
}


TEST_CASE(draw_settle_hides_a_hand_blended_away_from_the_weapon) {
  constexpr float Frame = 1.0f / 72.0f;
  VrDrawSettle settle;

  // The game blends the hand from 60 cm away to its place on the weapon
  float distance = 0.6f;
  float blended  = 0.0f;

  while (distance > 0.05f) {
    CHECK(!settle.update({ distance, 0.0f, 0.0f }, Frame));
    CHECK(settle.away() == (distance > VrDrawSettle::NearHand));
    distance -= 0.03f;
    blended  += Frame;
  }

  CHECK(!settle.settled());
  CHECK_NEAR(settle.farthest(), 0.6f, 1e-5);

  // Idle: steady, so it settles and shows
  bool took = false;
  float time = 0.0f;

  for (uint32_t i = 0; i < 30 && !took; i++) {
    took = settle.update({ 0.05f + 0.0001f * float(i), 0.0f, 0.0f }, Frame);
    time += Frame;
  }

  CHECK(took);
  CHECK(!settle.away());
  CHECK(time >= VrDrawSettle::SettleTime);
  CHECK(settle.awayTime() > 0.0f);
  CHECK(settle.awayTime() < blended);

  // Settled once: a reload moving the hand later does not hide it
  CHECK(!settle.update({ 0.5f, 0.0f, 0.0f }, Frame));
  CHECK(!settle.away());

  // A new weapon waits again
  settle.reset();
  CHECK(!settle.update({ 0.5f, 0.0f, 0.0f }, Frame));
  CHECK(settle.away());
}


TEST_CASE(draw_settle_keeps_a_hand_on_the_weapon_shown) {
  constexpr float Frame = 1.0f / 72.0f;
  VrDrawSettle settle;

  // A hand that stays near the weapon node never shows away
  for (uint32_t i = 0; i < 5; i++) {
    settle.update({ 0.03f * float(i % 2), 0.0f, 0.0f }, Frame);
    CHECK(!settle.away());
  }

  // A hand the game keeps moving far away is shown after the longest wait
  settle.reset();
  float time = 0.0f;
  float x = 0.2f;

  while (!settle.update({ x, 0.0f, 0.0f }, Frame)) {
    x    += 0.02f;
    time += Frame;
    CHECK(time < VrDrawSettle::MaxWait + Frame);
  }

  CHECK(!settle.away());
  CHECK(settle.timedOut());
}


TEST_CASE(draw_settle_waits_for_a_hand_held_still_far_away) {
  constexpr float Frame = 1.0f / 72.0f;
  VrDrawSettle settle;

  // The game holds the hand still 1.65 m from the weapon node, then
  // blends it in: steady that far is not settled
  float time = 0.0f;

  for (uint32_t i = 0; i < 30; i++) {
    CHECK(!settle.update({ 1.65f, 0.0f, 0.0f }, Frame));
    CHECK(settle.away());
    time += Frame;
  }

  float distance = 1.65f;

  while (distance > 0.1f) {
    distance = std::max(distance - 0.1f, 0.1f);
    CHECK(!settle.update({ distance, 0.0f, 0.0f }, Frame));
    time += Frame;
  }

  bool took = false;

  for (uint32_t i = 0; i < 30 && !took; i++) {
    took = settle.update({ 0.12f, 0.0f, 0.0f }, Frame);
    time += Frame;
  }

  CHECK(took);
  CHECK(!settle.timedOut());
  CHECK(!settle.away());
  CHECK(time < VrDrawSettle::MaxWait);

  // The trace starts at the far hand
  CHECK(settle.traceCount() > 1);
  CHECK_NEAR(settle.trace()[0], 1.65f, 1e-5);
}


TEST_CASE(rotation_between_turns_one_direction_onto_another) {
  const VrVector3 directions[] = {
    { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.3f, -0.2f, 0.9f },
    { 0.0f, -2.0f, 0.0f }, { -1.0f, 0.0f, 0.0f },
  };

  for (const VrVector3& from : directions) {
    for (const VrVector3& to : directions) {
      VrGameRotation r = vrComputeRotationBetween(from, to);
      VrVector3 turned = r * (from * (1.0f / vrLength(from)));
      VrVector3 target = to * (1.0f / vrLength(to));

      CHECK_NEAR(turned.x, target.x, 1e-4);
      CHECK_NEAR(turned.y, target.y, 1e-4);
      CHECK_NEAR(turned.z, target.z, 1e-4);

      // A rotation: orthonormal, no mirror
      CHECK_NEAR(vrRotationAngle(r * vrTranspose(r), { }), 0.0f, 1e-2);
    }
  }

  // The smallest one: a quarter turn stays a quarter turn
  CHECK_NEAR(vrRotationAngle(vrComputeRotationBetween({ 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }), { }), Pi / 2.0f, 1e-4);

  // The axis the two share is left alone
  VrVector3 z = vrComputeRotationBetween({ 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }) * VrVector3 { 0.0f, 0.0f, 1.0f };
  CHECK_NEAR(z.z, 1.0f, 1e-5);
}


TEST_CASE(turn_transform_keeps_its_pivot) {
  // A lighter lying along x in the hand, turned to stand along y about its
  // centre
  VrGameTransform lighter;
  lighter.rotate    = rotationZ(-Pi / 2.0f);
  lighter.translate = { 2.0f, 3.0f, 0.0f };

  VrVector3 pivot = { 4.0f, 3.0f, 0.0f };
  VrVector3 axis  = lighter.rotate * VrVector3 { 0.0f, 1.0f, 0.0f };
  VrGameTransform upright = vrTurnTransform(lighter, pivot, axis, { 0.0f, 1.0f, 0.0f });

  VrVector3 up = upright.rotate * VrVector3 { 0.0f, 1.0f, 0.0f };
  CHECK_NEAR(up.x, 0.0f, 1e-5);
  CHECK_NEAR(up.y, 1.0f, 1e-5);

  // The pivot, a point of the lighter, stays where it was
  VrVector3 local = vrTranspose(lighter.rotate) * (pivot - lighter.translate);
  VrVector3 moved = upright.rotate * local + upright.translate;
  CHECK_NEAR(moved.x, pivot.x, 1e-4);
  CHECK_NEAR(moved.y, pivot.y, 1e-4);
  CHECK_NEAR(moved.z, pivot.z, 1e-4);
}


TEST_CASE(aim_angles_follow_game_convention) {
  VrHeadAngles north = vrComputeAimAngles({ 0.0f, 2.0f, 0.0f });
  CHECK_NEAR(north.yaw, 0.0f, 1e-5);
  CHECK_NEAR(north.pitch, 0.0f, 1e-5);

  VrHeadAngles east = vrComputeAimAngles({ 1.0f, 0.0f, 0.0f });
  CHECK_NEAR(east.yaw, Pi / 2.0f, 1e-5);

  VrHeadAngles west = vrComputeAimAngles({ -1.0f, 0.0f, 0.0f });
  CHECK_NEAR(west.yaw, 3.0f * Pi / 2.0f, 1e-5);

  // Positive pitch looks down
  VrHeadAngles down = vrComputeAimAngles({ 0.0f, 1.0f, -1.0f });
  CHECK_NEAR(down.pitch, Pi / 4.0f, 1e-5);
}


TEST_CASE(two_handed_pose_turns_towards_the_supporting_hand) {
  VrGameCameraPose hand = northFacing({ 5.0f, 6.0f, 7.0f });

  VrGameCameraPose turned = vrComputeTwoHandedPose(hand, { 0.0f, 20.0f, 0.0f }, { 30.0f, 0.0f, 0.0f });
  checkVector(turned.forward, 1.0f, 0.0f, 0.0f);
  checkVector(turned.up, 0.0f, 0.0f, 1.0f);
  checkVector(turned.right, 0.0f, -1.0f, 0.0f);
  checkVector(turned.position, 5.0f, 6.0f, 7.0f);

  float h = std::sqrt(0.5f);
  VrGameCameraPose raised = vrComputeTwoHandedPose(hand, { 0.0f, 20.0f, 0.0f }, { 0.0f, 10.0f, 10.0f });
  checkVector(raised.forward, 0.0f, h, h);
  checkVector(raised.up, 0.0f, -h, h);
  checkVector(raised.right, 1.0f, 0.0f, 0.0f);
}


TEST_CASE(two_handed_pose_keeps_the_hand_when_aligned) {
  VrGameCameraPose hand = northFacing({ 0.0f, 0.0f, 0.0f });

  VrGameCameraPose same = vrComputeTwoHandedPose(hand, { 0.0f, 20.0f, -5.0f }, { 0.0f, 40.0f, -10.0f });
  checkVector(same.forward, 0.0f, 1.0f, 0.0f);
  checkVector(same.up, 0.0f, 0.0f, 1.0f);

  VrGameCameraPose none = vrComputeTwoHandedPose(hand, { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f });
  checkVector(none.forward, 0.0f, 1.0f, 0.0f);
}


TEST_CASE(held_transform_follows_its_controller) {
  // Half a turn around the controller's forward axis, held 10 units in
  // front of it and 2 units to its right
  VrGameTransform local;
  local.rotate.m[1][1] = -1.0f;
  local.rotate.m[2][2] = -1.0f;
  local.translate = { 10.0f, 0.0f, 2.0f };

  VrGameTransform held = vrComputeHeldTransform(eastFacing({ 1.0f, 2.0f, 3.0f }), local);

  // Facing east, right is south: the held up axis points down
  checkVector(held.translate, 11.0f, 0.0f, 3.0f);
  checkVector(held.rotate * VrVector3 { 1.0f, 0.0f, 0.0f }, 1.0f, 0.0f, 0.0f);
  checkVector(held.rotate * VrVector3 { 0.0f, 1.0f, 0.0f }, 0.0f, 0.0f, -1.0f);
  checkVector(held.rotate * VrVector3 { 0.0f, 0.0f, 1.0f }, 0.0f, 1.0f, 0.0f);
}


TEST_CASE(forearm_point_follows_the_hand) {
  VrGameTransform hand;
  hand.translate = { 1.0f, 2.0f, 3.0f };

  VrGameRotation identity;
  checkVector(vrComputeForearmPoint(hand, identity, identity,
    { 18.0f, 0.0f, 0.0f }, { 9.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }), -8.0f, 3.0f, 3.0f);

  // Whatever the rotations, the hand bone's own position lands on the hand
  hand.rotate = vrCameraRotation(eastFacing({ }));

  VrGameRotation wrist;
  wrist.m[0][0] = 0.0f; wrist.m[0][1] = -1.0f;
  wrist.m[1][0] = 1.0f; wrist.m[1][1] =  0.0f;

  VrGameRotation twist;
  twist.m[1][1] = 0.0f; twist.m[1][2] = -1.0f;
  twist.m[2][1] = 1.0f; twist.m[2][2] =  0.0f;

  VrVector3 wristOffset = { 18.0f, 1.0f, 0.0f };
  VrVector3 twistOffset = {  9.0f, 0.0f, 0.0f };

  // twistOffset + twist * point == wristOffset
  VrVector3 point = vrTranspose(twist) * (wristOffset - twistOffset);
  checkVector(vrComputeForearmPoint(hand, wrist, twist, wristOffset, twistOffset, point), 1.0f, 2.0f, 3.0f);
}


TEST_CASE(inverse_undoes_a_transform) {
  VrGameTransform t;
  t.rotate    = vrCameraRotation(eastFacing({ }));
  t.translate = { 3.0f, -4.0f, 5.0f };

  VrVector3 v = { 1.0f, 2.0f, 3.0f };
  VrVector3 back = apply(vrInverse(t), apply(t, v));
  checkVector(back, 1.0f, 2.0f, 3.0f);
}


TEST_CASE(mirrored_hand_pose_is_a_reflection_across_the_controller) {
  // A left hand a little forward and to the right of its controller, turned
  // about the controller's forward axis
  VrGameTransform left;
  left.rotate    = {{ { 1.0f, 0.0f,  0.0f },
                      { 0.0f, 0.0f, -1.0f },
                      { 0.0f, 1.0f,  0.0f } }};
  left.translate = { 2.0f, -1.0f, 3.0f };

  VrGameTransform right = vrMirrorHandPose(left);
  checkVector(right.translate, 2.0f, -1.0f, -3.0f);

  // Each bone axis is reflected across the controller's forward-up plane,
  // then the bone's own z axis is flipped
  for (uint32_t i = 0; i < 3; i++) {
    for (uint32_t j = 0; j < 3; j++) {
      float sign = ((i == 2) != (j == 2)) ? -1.0f : 1.0f;
      CHECK_NEAR(right.rotate.m[i][j], sign * left.rotate.m[i][j], 1e-6);
    }
  }

  // Mirroring twice gives the pose back, and the result is a rotation
  VrGameTransform back = vrMirrorHandPose(right);
  checkVector(back.translate, 2.0f, -1.0f, 3.0f);
  checkVector(right.rotate * VrVector3 { 0.0f, 0.0f, 1.0f },
    0.0f, 1.0f, 0.0f);
}


TEST_CASE(barrel_direction_gives_the_node_heading_and_pitch) {
  // The game's FromEulerAnglesZXY, whose inverse it uses to fire from a
  // third-person weapon's projectile node
  float heading = 0.7f;
  float pitch   = -0.3f;

  for (float roll : { 0.0f, 1.2f, -2.5f }) {
    VrGameRotation node = rotationZ(heading) * rotationX(pitch) * rotationY(roll);
    VrHeadAngles angles = vrComputeAimAngles(vrComputeBarrelDirection(node));
    CHECK_NEAR(angles.yaw, heading, 1e-4);
    CHECK_NEAR(angles.pitch, pitch, 1e-4);
  }
}


TEST_CASE(quaternions_follow_the_game_convention) {
  // A quarter turn about Z, as NiQuaternion::ToRotation builds it: x goes to y
  VrQuaternion quarter = vrQuaternionFromAxisAngle({ 0.0f, 0.0f, 1.0f }, Pi / 2.0f);
  VrGameRotation r = vrGameRotationFromQuaternion(quarter);

  checkVector(r * VrVector3 { 1.0f, 0.0f, 0.0f }, 0.0f, 1.0f, 0.0f);
  checkVector(r * VrVector3 { 0.3f, -0.2f, 0.5f },
    vrRotate(quarter, { 0.3f, -0.2f, 0.5f }).x,
    vrRotate(quarter, { 0.3f, -0.2f, 0.5f }).y,
    vrRotate(quarter, { 0.3f, -0.2f, 0.5f }).z);
}


TEST_CASE(quaternions_round_trip_game_rotations) {
  const VrGameRotation rotations[] = {
    VrGameRotation(),
    rotationX(0.7f) * rotationY(-1.2f),
    rotationZ(Pi) * rotationX(0.1f),
    rotationY(Pi * 0.9f) * rotationZ(2.5f) * rotationX(-2.0f),
  };

  for (const VrGameRotation& r : rotations) {
    VrGameRotation back = vrGameRotationFromQuaternion(vrQuaternionFromGameRotation(r));

    for (uint32_t i = 0; i < 3; i++) {
      for (uint32_t j = 0; j < 3; j++)
        CHECK_NEAR(back.m[i][j], r.m[i][j], 1e-4);
    }
  }
}

TEST_CASE(recoil_filters_non_guns_and_resets_on_switch) {
  VrRecoil r;
  int gun, other;
  for (int type = 0; type <= 13; ++type) {
    r.fire(&gun, {type, false, 1, 4, 25, 0, 0, 0, 0}, false);
    auto pulse = r.step(&gun, 1.f/72);
    CHECK((pulse.right > 0) == (type >= 3 && type <= 9));
    CHECK(pulse.left == 0);
    CHECK(r.step(&other, 1.f/72).right == 0);
    CHECK(!r.active(&gun));
  }
}

TEST_CASE(recoil_bracing_and_weapon_intensity) {
  VrRecoil a, b, c;
  VrShotData rifle {5, false, 1, 20, 110, 0, .85f, 1, .2f};
  VrShotData light {3, false, 1, 3, 10, 0, .1f, 0, .02f};
  a.fire(&rifle, rifle, false);
  b.fire(&rifle, rifle, true);
  c.fire(&light, light, false);
  auto p = a.step(&rifle, .03f);
  auto q = b.step(&rifle, .03f);
  auto s = c.step(&light, .03f);
  CHECK(p.right > s.right && p.ns > s.ns && p.right <= 1);
  CHECK(q.left > 0 && q.left < q.right && p.left == 0);
  CHECK(b.pitch.x < a.pitch.x && b.back.x < a.back.x);
  CHECK(a.step(&rifle, .01f).right == 0);
}

TEST_CASE(recoil_one_impulse_per_shell) {
  VrRecoil a,b;
  VrShotData shell {5, false, 7, 8, 70, 0, 0, .8f, .1f};
  for (int i=0; i<7; ++i) a.fire(&shell, shell, true);
  b.fire(&shell, shell, true);
  a.step(&shell, .025f);
  b.step(&shell, .025f);
  CHECK_NEAR(a.pitch.x,b.pitch.x,1e-6f);
  CHECK_NEAR(a.back.x,b.back.x,1e-6f);
  a.fire(&shell, shell, true);
  CHECK(a.step(&shell,.01f).right > 0);
}

TEST_CASE(recoil_stereo_pose_and_frame_rate_independence) {
  VrShotData d {5, false, 1, 9, 60, 0, 0, .5f, .2f};
  VrRecoil a,b;
  a.fire(&d,d,true);
  b.fire(&d,d,true);
  for(int i=0;i<4;i++) a.step(&d,1.f/72);
  for(int i=0;i<5;i++) b.step(&d,1.f/90);
  CHECK_NEAR(a.pitch.x,b.pitch.x,1e-6f);
  auto first = northFacing({});
  auto second = first;
  a.apply(first);
  a.apply(second);
  CHECK(first.forward.z > 0 && first.position.y < 0);
  CHECK_NEAR(vrLength(first.forward-second.forward),0.f,1e-6f);
  CHECK_NEAR(vrDot(first.forward, first.up),0.f,1e-6f);
  CHECK_NEAR(vrLength(first.right),1.f,1e-6f);
}

TEST_CASE(recoil_burst_is_bounded_and_settles) {
  VrRecoil a;
  VrShotData d {6,true,1,1,180,30,1,1,.4f};
  for(int i=0;i<360;i++) {
    if (i%2 == 0) a.fire(&d,d,false);
    auto p = a.step(&d,1.f/72);
    CHECK((p.right>0)==(i%2 == 0));
    CHECK(p.ns <= 22000000);
    CHECK(a.pitch.x <= .24f && a.back.x <= .065f);
  }
  for(int i=0;i<144;i++) a.step(&d,1.f/72);
  CHECK(!a.active(&d));
}

TEST_CASE(scoped_travel_preserves_special_and_longer_projectiles) {
  CHECK_NEAR(vrScopedTravel(4000.f,1,1),300.f*VrGameUnitsPerMetre,1e-4);
  CHECK(vrScopedTravel(4000.f,1,0)>4000.f);
  CHECK(vrScopedTravel(0,1,0)==0);
  CHECK(vrScopedTravel(-1,1,0)==-1);
  CHECK(vrScopedTravel(40000,1,0)==40000);
  for(unsigned flag : {2u,4u,1024u}) CHECK(vrScopedTravel(3000,1,flag)==3000);
  for(unsigned kind : {2u,4u,8u,16u}) CHECK(vrScopedTravel(3000,kind,0)==3000);
}

TEST_CASE(recoil_gra_rifle_has_visible_first_frame_and_recovery) {
  VrShotData rifle {5,false,1,20,110,1,1,1,.4f};
  VrRecoil r;
  r.fire(&rifle,rifle,true);
  r.step(&rifle,1.f/72);
  CHECK(r.pitch.x > 1.f*Pi/180.f);
  CHECK(r.back.x > .01f);
  for(int i=1;i<5;i++) r.step(&rifle,1.f/72);
  CHECK(r.pitch.x > 3.f*Pi/180.f);
  CHECK(r.back.x > .015f);
  for(int i=0;i<144;i++) r.step(&rifle,1.f/72);
  CHECK(!r.active(&rifle));
}

TEST_CASE(scope_flight_uses_world_origin_and_reticle_axes) {
  auto pose=northFacing({200,-300,400});
  checkVector(vrShotInScope(pose,pose.position),0,0,0);
  auto point=pose.position+VrVector3{1,100,-2}*VrGameUnitsPerMetre;
  checkVector(vrShotInScope(pose,point),1,-2,100);
  pose.right={0,0,1};
  pose.up={-1,0,0};
  checkVector(vrShotInScope(pose,point),-2,-1,100);
}

TEST_CASE(scope_flight_handles_pitched_reticle) {
  VrGameCameraPose pose={{0,.8f,.6f},{0,-.6f,.8f},{1,0,0},{-30,10,50}};
  auto point=pose.position+pose.forward*(50*VrGameUnitsPerMetre);
  checkVector(vrShotInScope(pose,point),0,0,50);
}
