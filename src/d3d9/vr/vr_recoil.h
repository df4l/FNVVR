#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include "vr_math.h"
#include "vr_game_space.h"

namespace dxvk {

  // Values from the equipped TESObjectWEAP, including overrides by plugins.
  struct VrShotData {
    int type;
    bool automatic;
    unsigned pellets;
    float weight, damage, rate, motorLeft, motorRight, duration;
  };

  struct VrShotPulse {
    float right = 0, left = 0;
    int64_t ns = 0;
  };

  struct VrRecoil {
    // Critically damped response. A velocity impulse of e*w peaks at 1.
    struct Spring {
      float x = 0, v = 0;

      void impulse(float peak, float w) {
        v += 2.71828183f * w * peak;
      }

      void advance(float dt, float w, float limit) {
        float e = std::exp(-w * dt);
        float b = v + w * x;
        x = (x + dt * b) * e;
        v = (v - dt * w * b) * e;
        if (std::abs(x) > limit) {
          x = std::copysign(limit, x);
          v = 0;
        }
        if (std::abs(x) < 1e-6f && std::abs(v) < 1e-5f)
          x = v = 0;
      }
    };

    Spring pitch, yaw, back;
    const void* owner = nullptr;
    float omega = 30;
    VrShotPulse pulse;
    uint32_t sequence = 0x7f4a7c15u;
    unsigned remaining = 0;

    static float bounded(float v, float low, float high) {
      return std::isfinite(v) ? std::clamp(v, low, high) : low;
    }

    void fire(const void* form, const VrShotData& d, bool supported) {
      if (!form || d.type < 3 || d.type > 9)
        return;
      if (form != owner) {
        *this = {};
        owner = form;
      }
      // Create runs once for each pellet. Only the first kicks the gun.
      if (remaining) {
        --remaining;
        return;
      }
      remaining = std::clamp(d.pellets, 1u, 255u) - 1;
      bool pistol = d.type == 3 || d.type == 4;
      bool energy = d.type == 4 || d.type == 7;
      bool heavy = d.type == 8;
      bool launcher = d.type == 9;
      float rate = d.automatic ? bounded(d.rate, 1, 60) : 1;
      float power = std::sqrt(bounded(d.damage, 1, 180) / 40.f);
      float inertia = std::sqrt((pistol ? 3.f : 8.f) / bounded(d.weight, 1, 45));
      float motor = std::max(bounded(d.motorLeft, 0, 1), bounded(d.motorRight, 0, 1));
      float drive = (0.32f + power * 0.68f) * (0.87f + 0.26f * motor);
      if (energy) drive *= 0.54f;
      if (launcher) drive *= 1.15f;
      if (d.pellets > 1 && !energy) drive *= 1.17f;
      float cycle = d.automatic ? std::min(1.f, std::sqrt(6.f / rate)) : 1.f;
      float kick = drive * bounded(inertia, 0.55f, 1.5f) * cycle;
      omega = bounded(28.f - 7.f * power + (d.automatic ? rate * .65f : 0), 15, 42);
      float rise = (pistol ? 6.4f : heavy ? 2.5f : 5.4f) * kick;
      if (supported) rise *= pistol ? 0.72f : 0.68f;
      // Local axes follow the grip, including cant. No camera shake.
      sequence = sequence * 1664525u + 1013904223u;
      float side = float(sequence >> 8) / 8388608.f - 1.f;
      float radians = bounded(rise, 0.2f, 11.f) * 0.017453293f;
      pitch.impulse(radians, omega);
      yaw.impulse(radians * 0.16f * side, omega);
      back.impulse(0.039f * kick * (supported ? 0.84f : 1.f), omega * 1.65f);
      float strength = bounded(0.09f + drive * 0.55f + motor * 0.13f, 0.18f, 1.f);
      float ms = bounded(11.f + 26.f * drive + 60.f * bounded(d.duration, 0, 0.4f),
                         10.f, std::min(85.f, 650.f / rate));
      pulse = { strength, supported ? strength * (pistol ? 0.44f : 0.68f) : 0.f,
                int64_t(ms * 1000000.f) };
    }

    VrShotPulse step(const void* form, float dt) {
      if (!form || owner != form || !std::isfinite(dt) || dt > 0.25f) {
        *this = {};
        return {};
      }
      remaining = 0;
      VrShotPulse out = pulse;
      pulse = {};
      // A missed display interval must not consume the entire visible kick.
      dt = out.ns ? bounded(dt, 1.f/240, 1.f/30) : std::max(dt, 0.f);
      pitch.advance(dt, omega, 0.24f);
      yaw.advance(dt, omega, 0.055f);
      back.advance(dt, omega * 1.65f, 0.065f);
      return out;
    }

    bool active(const void* form) const {
      return form && owner == form && (pitch.x || yaw.x || back.x);
    }

    void apply(VrGameCameraPose& pose) const {
      pose.position = pose.position - pose.forward * (back.x * VrGameUnitsPerMetre);
      float c = std::cos(yaw.x), s = std::sin(yaw.x);
      auto forward = pose.forward * c + pose.right * s;
      pose.right = pose.right * c - pose.forward * s;
      c = std::cos(pitch.x);
      s = std::sin(pitch.x);
      pose.forward = forward * c + pose.up * s;
      pose.up = pose.up * c - forward * s;
    }
  };
}
