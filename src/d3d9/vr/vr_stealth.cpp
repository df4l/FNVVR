#include "vr_stealth.h"
#include "vr_game_addresses.h"
#include "vr_game_memory.h"
#include "../../util/log/log.h"

#include <atomic>
#include <cstring>
#include <string>
#include <mutex>

namespace dxvk::stealth {
  namespace {
    using namespace VrGame::Stealth;
    using Ref = uintptr_t;
    using KillFn = void (__thiscall*)(Ref, Ref, float);
    using QueueFn = void (__thiscall*)(Ref, Ref, float*, void*);
    using PairFn = void (__thiscall*)(Ref, Ref);
    using SingleFn = void (__thiscall*)(Ref);
    using ReactionFn = int (__thiscall*)(Ref, Ref, uint8_t*);
    using CrimeFn = void (__thiscall*)(Ref, int, bool);
    using DetectFn = int (__thiscall*)(Ref, Ref, int);
    using SneakFn = bool (__thiscall*)(Ref);

    thread_local Context state;
    std::mutex guard;
    Shots shots;
    Deferred deferred;
    std::atomic<bool> enabled{false};

    template<typename T>
    T read(Ref addr) {
      T value;
      std::memcpy(&value, reinterpret_cast<const void*>(addr), sizeof(T));
      return value;
    }

    Ref player() { return read<Ref>(VrGame::Player); }

    bool isHidden(Ref p) {
      if (!p || !reinterpret_cast<SneakFn>(VrGame::ActorIsSneaking)(p))
        return false;
      return hidden(true, read<uint8_t>(p + VrGame::PlayerInCombat),
        read<uint8_t>(p + VrGame::PlayerInCombat + 1), read<uint8_t>(p + Caution),
        reinterpret_cast<DetectFn>(Detect)(Lists, p, 0));
    }

    // The constructor assigns the shooter before SetObjectReference.
    void __fastcall launch(Ref projectile, void*, Ref base) {
      if (enabled) {
        Ref p = player();
        bool quiet = p && read<Ref>(projectile + Shooter) == p && isHidden(p);
        std::lock_guard<std::mutex> lock(guard);
        shots.launch(projectile, quiet);
      }
      reinterpret_cast<PairFn>(SetBase)(projectile, base);
    }

    void __fastcall beginHit(Ref victim, void*, Ref data) {
      Ref p = player();
      bool concealed = false;
      if (enabled && data && p && read<Ref>(data + VrGame::HitAggressor) == p) {
        Ref source = read<Ref>(data + VrGame::HitProjectile);
        concealed = isHidden(p);
        if (source) {
          std::lock_guard<std::mutex> lock(guard);
          concealed = shots.concealed(source, concealed);
        }
      }
      state.begin(victim, concealed);
      reinterpret_cast<PairFn>(SetHit)(victim, data);
    }

    void __fastcall endHit(Ref victim, void*) {
      state.end();
      reinterpret_cast<SingleFn>(ClearHit)(victim);
    }

    void kill(Ref victim, Ref killer, float damage, bool protect) {
      Ref previous = state.killing;
      state.killing = enabled && protect && victim != killer && killer && killer == player() ? victim : 0;
      reinterpret_cast<KillFn>(Kill.start)(victim, killer, damage);
      state.killing = previous;
    }

    void __fastcall damageKill(Ref victim, void*, Ref killer, float damage) {
      kill(victim, killer, damage, state.hit(victim));
    }

    // CheckExplosion calls Kill directly only for the live inventory
    // projectile (flag 0x400). Its area explosion already has no shooter.
    void __fastcall inventoryKill(Ref victim, void*, Ref killer, float damage) {
      kill(victim, killer, damage, true);
    }

    void __fastcall enqueue(Ref queue, void*, Ref victim, float* damage, void* limb) {
      if (enabled && victim && damage) {
        std::lock_guard<std::mutex> lock(guard);
        deferred.put({victim, read<uint32_t>(victim + VrGame::FormId), *damage,
          state.hit(victim) || state.killing == victim});
      }
      reinterpret_cast<QueueFn>(Queue)(queue, victim, damage, limb);
    }

    void __fastcall queuedKill(Ref victim, void*, Ref killer, float damage) {
      bool quiet = false;
      if (enabled && victim) {
        std::lock_guard<std::mutex> lock(guard);
        quiet = deferred.take(victim, read<uint32_t>(victim + VrGame::FormId), damage);
      }
      kill(victim, killer, damage, quiet);
    }

    // Kill has just set bMurderAlarm and is testing the player's faction.
    // Clear only the pending report, including for a deferred DoDeathStuff.
    int __fastcall reaction(Ref victim, void*, Ref other, uint8_t* crime) {
      int result = reinterpret_cast<ReactionFn>(Reaction)(victim, other, crime);
      if (enabled && state.quiet(victim, other, player()))
        *reinterpret_cast<uint8_t*>(victim + Murder) = 0;
      return result;
    }

    // Both actor helpers iterate all crime-tracking factions. Intercept
    // before counters and infamy are applied, only at these death sites.
    // Keep witness checks, karma and scripted reputation changes intact.
    template<Ref original>
    void __fastcall factionCrime(Ref victim, void*, int amount, bool modifyRep) {
      if (enabled && state.exemptFromCrime(victim))
        return;
      reinterpret_cast<CrimeFn>(original)(victim, amount, modifyRep);
    }

    // Match exact direct calls within the verified function extent. Reject
    // missing, replaced or extra sites before writing any redirects.
    Ref locate(Range fn, Ref target, size_t count = 1) {
      if (!VrGameMemory::readable(fn.start, fn.length))
        return 0;
      size_t found = 0;
      Ref last = 0;
      for (Ref at = fn.start; at + 5 <= fn.start + fn.length; ++at) {
        Ref to = 0;
        if (read<uint8_t>(at) == 0xe8 && VrGameMemory::callTarget(at, &to) && to == target) {
          last = at;
          ++found;
        }
      }
      return found == count ? last : 0;
    }

    struct Hook {
      Range fn;
      Ref target;
      const void* replacement;
      size_t count = 1;
      Ref site = 0;
    };
  }

  void install() {
    if (enabled) return;
    Hook hooks[] = {
      {Projectile, SetBase, reinterpret_cast<const void*>(&launch)},
      {HitMe, SetHit, reinterpret_cast<const void*>(&beginHit)},
      {HitMe, ClearHit, reinterpret_cast<const void*>(&endHit), 2},
      {Health, Kill.start, reinterpret_cast<const void*>(&damageKill)},
      {Explosion, Kill.start, reinterpret_cast<const void*>(&inventoryKill)},
      {Health, Queue, reinterpret_cast<const void*>(&enqueue)},
      {Kill, Queue, reinterpret_cast<const void*>(&enqueue)},
      {Unpack, Kill.start, reinterpret_cast<const void*>(&queuedKill)},
      {Kill, Reaction, reinterpret_cast<const void*>(&reaction)},
      {Kill, MinorCrime, reinterpret_cast<const void*>(&factionCrime<MinorCrime>)},
    };
    if (!locate(Hud, Detect)) {
      Logger::warn("VR: Stealth kills disabled, unknown sneak meter");
      return;
    }
    for (auto& h : hooks) {
      h.site = locate(h.fn, h.target, h.count);
      if (!h.site) {
        Logger::warn("VR: Stealth kills disabled, unexpected call to " + std::to_string(h.target));
        return;
      }
    }
    for (auto& h : hooks) {
      if (!VrGameMemory::redirectCall(h.site, h.target, h.replacement)) {
        Logger::warn("VR: Stealth redirects incomplete, keeping vanilla alarms");
        return;
      }
    }
    // Normally reaction() already prevents MurderAlarm. Keep a second
    // guard for an alarm raised synchronously by another death handler.
    Ref major = locate(MurderAlarm, MajorCrime);
    if (!major || !VrGameMemory::redirectCall(major, MajorCrime,
            reinterpret_cast<const void*>(&factionCrime<MajorCrime>)))
      Logger::warn("VR: Secondary faction crime guard unavailable");
    enabled = true;
    Logger::info("VR: Hidden kills and live inventory explosives suppress murder alarms and faction infamy");
  }
}
