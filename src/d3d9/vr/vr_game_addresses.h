#pragma once

#include <cstddef>
#include <cstdint>

namespace dxvk {

  /**
   * \brief Locations in FalloutNV.exe 1.4.0.525
   *
   * Every game address used by the VR layer is defined here. The
   * sources and how each one was verified are in findings/vr-render-hooks.md,
   * and in findings/hud.md for the HUD.
   */
  namespace VrGame {
    // Steam 1.4.0.525. Bound call lookups to individual functions (PC
    // symbol extents from momusdigital/fnv_decomp 25c25ec, build/units.json).
    namespace Stealth {
      struct Range { uintptr_t start; size_t length; };
      constexpr Range Hud          {0x7732D0, 733};
      constexpr Range Projectile   {0x9BBEF0, 1399};
      constexpr Range HitMe        {0x89A760, 11898};
      constexpr Range Health       {0x898650, 415};
      constexpr Range Explosion    {0x9C3190, 1938};
      constexpr Range Kill         {0x89D900, 7128};
      constexpr Range Unpack       {0x87B990, 5312};
      constexpr uintptr_t SetBase  = 0x575690;
      constexpr uintptr_t SetHit   = 0x8A52C0;
      constexpr uintptr_t ClearHit = 0x8A5300;
      constexpr uintptr_t Queue    = 0x87AFF0;
      constexpr uintptr_t Reaction = 0x8B87A0;
      constexpr Range MurderAlarm  {0x8C09E0, 1242};
      constexpr uintptr_t MinorCrime = 0x8B7C00;
      constexpr uintptr_t MajorCrime = 0x8B7D20;
      constexpr uintptr_t Detect   = 0x973710;
      constexpr uintptr_t Lists    = 0x11E0E80;
      constexpr uintptr_t Shooter  = 0xFC;
      constexpr uintptr_t Caution  = 0x5F8;
      constexpr uintptr_t Murder   = 0xC4;
    }

    /** Call to Main::Swap in the main loop's frame function, after the game logic */
    constexpr uintptr_t SwapCallSite = 0x0086EDE8;

    /** Main::Swap, __thiscall without stack arguments: draws the world and the HUD, then presents */
    constexpr uintptr_t Swap = 0x0086FF70;

    /**
     * The game's frame timer, see findings/main-loop.md §2. The main loop
     * updates appTimer (BSTimer) through the call below to BSTimer::Update
     * (__fastcall, timer in ECX, no stack arguments). It reads the tick
     * count through the GetTickCount import and takes the step in whole
     * milliseconds, at most 166, and sleeps up to 10 ms when the step is
     * shorter. BSTimer::Update(ms) (__thiscall, one stack argument) is the
     * part that takes the tick count as an argument; with a fixed step it
     * takes that step instead, without sleeping. BSTimer: +0x00 disabled
     * (byte), +0x04 fixed step in ms (float, 0 when off), +0x10 step before
     * the time multiplier (float, seconds), +0x14 last tick and +0x18 first
     * tick (ms, the last one relative to the first), +0x1D the tick count had
     * not advanced (byte).
     */
    constexpr uintptr_t TimerUpdateCallSite = 0x0086F296;
    constexpr uintptr_t TimerUpdate         = 0x00771520;
    constexpr uintptr_t TimerUpdateMs       = 0x00AA4EE0;
    constexpr uintptr_t AppTimer            = 0x011F6394;
    constexpr uintptr_t TickCountImport     = 0x00FDF060;
    constexpr uintptr_t TimerDisabled       = 0x00;
    constexpr uintptr_t TimerFixedStep      = 0x04;
    constexpr uintptr_t TimerStep           = 0x10;
    constexpr uintptr_t TimerLastTime       = 0x14;
    constexpr uintptr_t TimerFirstTime      = 0x18;
    constexpr uintptr_t TimerNoTick         = 0x1D;
    constexpr size_t    TimerSize           = 0x20;

    /**
     * States in which the frame timer keeps the game's own step (the New
     * Vegas Tick Fix does the same): BGSSaveLoadGame* with its flags at
     * +0x244, bit 2 set while a save loads (BGSSaveLoadGame::IsLoading
     * 0x0042CE10); a byte set while a new game loads; a byte set during the
     * pause menu's fade. See findings/main-loop.md §2.
     */
    constexpr uintptr_t SaveLoadGame        = 0x011DDF38;
    constexpr uintptr_t SaveLoadFlags       = 0x244;
    constexpr uint32_t  SaveLoadLoading     = 0x2;
    constexpr uintptr_t LoadingNewGame      = 0x011D8907;
    constexpr uintptr_t PauseFade           = 0x011DEA2D;

    /**
     * Value of the fMaxTime:HAVOK setting (float, seconds, 1/60 by default):
     * Havok's simulation step, scaled by the time multiplier, read every
     * frame by bhkWorld::SetDeltaTime 0x00C66760 and bhkWorld::Update.
     */
    constexpr uintptr_t HavokMaxStep        = 0x01267B38;

    /** Call to RenderInterface in InterfaceManager::Click, right before the HUD is drawn */
    constexpr uintptr_t RenderInterfaceCallSite = 0x007144D3;

    /** InterfaceManager::RenderInterface, __thiscall with two stack arguments */
    constexpr uintptr_t RenderInterface = 0x007134D0;

    /**
     * Function that places the world camera from the player each frame,
     * __thiscall on Main without arguments. It is called from three render
     * paths, after the world has been drawn, and the camera is final when
     * it returns.
     */
    constexpr uintptr_t PlaceCamera = 0x00874C10;

    /** The three calls to PlaceCamera: world render, pause-menu render, wireframe render */
    constexpr uintptr_t PlaceCameraCallSites[] = { 0x00870F33, 0x00870927, 0x00870AF8 };

    /**
     * NiCamera::UpdateWorldData, __thiscall with one argument. The game
     * recomputes the camera's world transform from its parent and local
     * transforms through it, which discards a pose written earlier. The
     * table entry is in the NiCamera virtual function table.
     */
    constexpr uintptr_t CameraUpdateWorldData     = 0x00A711B0;
    constexpr uintptr_t CameraUpdateWorldDataSlot = 0x0109CC54;

    /** Returns the world NiCamera*, __cdecl without arguments */
    constexpr uintptr_t GetWorldCamera = 0x00524C90;

    /** Refreshes the cached matrices of a NiCamera, __thiscall without arguments */
    constexpr uintptr_t CameraUpdateWorldToCamera = 0x00A70BA0;

    /**
     * BoundInFrustum (0x004B5FF0, used by NodeInFrustum and PointInFrustum)
     * keeps the frustum planes of the last camera it was given, and only
     * sets them again for another camera pointer or another value of the
     * game's time, see findings/render.md "Frustum plane cache". The
     * checked site stores that camera.
     */
    constexpr uintptr_t FrustumCacheCamera     = 0x011C632C;
    constexpr uintptr_t FrustumCacheStoreSite  = 0x004B6090;
    constexpr uint8_t   FrustumCacheStore[]    = { 0x89, 0x0D, 0x2C, 0x63, 0x1C, 0x01 };

    /**
     * Call to XInputGetState in OSInputGlobals::Poll, and the game's import
     * thunk (a jump through the XInput import) that it calls
     */
    constexpr uintptr_t XInputPollCallSite  = 0x00A2304C;
    constexpr uintptr_t XInputGetStateThunk = 0x009F996E;

    /**
     * The thunk's own bytes (jmp [XInputGetState import]), and the
     * XINPUT_STATE that OSInputGlobals::Poll fills. JIP LN replaces the
     * thunk with a jump to a hook that tells that buffer from the other
     * callers', see findings/nvse-compat.md §5.1.
     */
    constexpr uint8_t   XInputGetStateThunkBytes[] = { 0xFF, 0x25, 0x94, 0xF3, 0xFD, 0x00 };
    constexpr uintptr_t XInputPollState     = 0x011F35A8;

    /**
     * The game's input object (OSInputGlobals*) and its gamepad binding
     * table: one gamepad input code per ControlCode, 0xFF when unbound.
     * See findings/input.md.
     */
    constexpr uintptr_t InputGlobals             = 0x011F35CC;
    constexpr uintptr_t InputControllerBindings  = 0x1BE8;

    /** The player (PlayerCharacter**) */
    constexpr uintptr_t Player = 0x011DEA3C;

    /**
     * Call to the player's look handler in PlayerCharacter::Update, and the
     * handler: __thiscall with four stack arguments, returns a bool. It
     * turns the player from the mouse or the right stick, or follows the
     * VATS camera. See findings/input.md, motion controls.
     */
    constexpr uintptr_t LookCallSite = 0x0093F8D9;
    constexpr uintptr_t HandleLook   = 0x009445B0;

    /** MobileObject::SetLooking, __thiscall with a float: sets the pitch, clamped to about 89 degrees */
    constexpr uintptr_t SetLooking = 0x00931D90;
    constexpr uint8_t   SetLookingPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x89, 0x4D, 0xF4 };

    /** Virtual function table slots of the player: heading setter (__thiscall, float) and sit state getter */
    constexpr uintptr_t SetHeadingSlot    = 0x2C4;
    constexpr uintptr_t GetSitStateSlot   = 0x214;

    /** Fields of the player: pitch and heading in radians, position, life state, disabled controls */
    constexpr uintptr_t RefPitch          = 0x24;
    constexpr uintptr_t RefHeading        = 0x2C;
    constexpr uintptr_t RefLocation       = 0x30;
    constexpr uintptr_t ActorLifeState    = 0x108;
    constexpr uintptr_t PlayerDisabledControls = 0x680;
    constexpr uint8_t   ControlMovement   = 0x1;
    constexpr uint8_t   ControlLook       = 0x2;
    constexpr uint8_t   ControlSneak      = 0x40;

    /**
     * Actor::IsSneaking, __thiscall without arguments, returns a bool: the
     * sneak bit (0x400) of the actor's move mode, unless it swims. Checked
     * against its first bytes (... call Actor::GetMoveMode). The Sneak
     * control toggles that bit in PlayerCharacter::Update when it is
     * pressed (0x00940D54). See findings/sneak.md.
     */
    constexpr uintptr_t ActorIsSneaking = 0x004997B0;
    constexpr uint8_t   ActorIsSneakingPrologue[] = {
      0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D, 0xFC, 0x8B, 0x4D, 0xFC, 0xE8,
    };

    /**
     * Weapon in the hand, see findings/weapon.md.
     *
     * Main::PlaceCamera draws the first-person model around the origin: it
     * sets the root's translation to zero, calls NiAVObject::Update
     * (__thiscall, one stack argument) on it at this site and restores the
     * translation. The first-person camera (NiCamera*, Main+0xA0) is placed
     * relative to the root as well.
     */
    constexpr uintptr_t FirstPersonUpdateCallSite = 0x00874F55;
    constexpr uintptr_t ObjectUpdate              = 0x00A59C60;
    constexpr uintptr_t MainFirstPersonCamera     = 0xA0;
    constexpr uintptr_t FirstPersonZeroSite       = 0x00874F41;
    constexpr uint8_t   FirstPersonZero[]         = { 0x68, 0x6C, 0x42, 0x1F, 0x01 };
    constexpr uintptr_t FirstPersonCameraSite     = 0x00874F16;
    constexpr uint8_t   FirstPersonCamera[]       = { 0x81, 0xC1, 0xA0, 0x00, 0x00, 0x00 };

    /**
     * RenderPipBoy (0x008761E0) sets the first-person root's translation to
     * the draw origin and updates it again at this site (NiAVObject::Update),
     * before it draws the model for depth and the Pip-Boy screen, see
     * findings/pipboy.md §3.4
     */
    constexpr uintptr_t PipBoyModelUpdateCallSite = 0x008762C6;

    /**
     * Call to Projectile::Create in TESObjectWEAP::Fire (0x00523150), and the
     * function: __cdecl with 16 arguments, see ProjectileCreateFn
     */
    constexpr uintptr_t ProjectileCreateCallSite = 0x005245BD;
    constexpr uintptr_t ProjectileCreate         = 0x009BCA60;

    /**
     * Calls to TESObjectWEAP::EjectShellCasing, and the function: __thiscall
     * with the actor as its stack argument. The first call ends
     * TESObjectWEAP::Fire for automatic weapons, the second is in
     * Actor::HandlePostAnimationActions, when the weapon's animation ejects.
     * The casing starts at the world transform of the CasingNodeName node.
     * See findings/weapon.md §12.
     */
    constexpr uintptr_t EjectCasingCallSites[] = { 0x00524A93, 0x008BB4C5 };
    constexpr uintptr_t EjectCasing            = 0x00524DB0;

    /**
     * Call to PlayerCharacter::GetWeaponSightingNode (__thiscall, no
     * argument) in Main::DrawWorld_MTRender1stPerson (0x00875110), before
     * the foreground effects such as shell casings: when the game aims down
     * sights it returns the weapon's sight, and the world camera is moved
     * from the model's camera node to it while they are drawn.
     */
    constexpr uintptr_t EffectSightCallSite = 0x00875650;
    constexpr uintptr_t WeaponSightingNode  = 0x007721A0;

    /**
     * Call to PlayerCharacter::ApplyAutoAimActor in Projectile::AimProjectile
     * (0x009BD860), which Projectile::Create reaches for the player's
     * projectiles, and the function: __thiscall with 7 stack arguments, see
     * ApplyAutoAimFn. It turns the projectile towards the point under the
     * camera's centre, findings/weapon.md §9.
     */
    constexpr uintptr_t AutoAimCallSite = 0x009BD9E2;
    constexpr uintptr_t ApplyAutoAim    = 0x00965620;

    /**
     * Thrown weapons, see findings/throw.md (GOG database).
     * TESObjectWEAP::Fire(actor) is __thiscall with one stack argument; for
     * a weapon of type 10 to 13 it launches from the hand's weapon node,
     * spends one of the weapons and culls the node's model (child 0), or
     * unequips the weapon when it was the last. Projectile::AddInitialVelocity
     * calls Projectile::GetSpeed (__thiscall, returns a float) at the site
     * below to push a Havok projectile (grenades) along its Y axis;
     * missiles read GetSpeed again as they move. GetSpeed is
     * (fArrowWeakSpeed * (1 - power) + speed * power) * the speed multiplier
     * at +0xD0. Projectile::Launch gives the player's thrown and placed weapons
     * (TESObjectWEAP::IsThrownWeapon: ranged but not a gun) the power
     * min(1, fArrowBowTimerBase + mult * the player's release timer at
     * +0x730), which the game sets to 10 for V.A.T.S. throws. The weapon's
     * attack animation (TESObjectWEAP::GetAttackAnim 0x0051F5F0) is a byte
     * at +0x11D.
     */
    constexpr uintptr_t WeaponFire                 = 0x00523150;
    constexpr uint8_t   WeaponFirePrologue[]       = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x3C, 0x4E, 0xEF, 0x00,
                                                       0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
    constexpr uintptr_t ProjectileSpeedCallSite    = 0x009BEBD9;
    constexpr uintptr_t ProjectileGetSpeed         = 0x009669C0;
    constexpr uintptr_t ProjectileSpeedMult        = 0xD0;
    constexpr uintptr_t PlayerProjectileReleaseTimer = 0x730;
    constexpr float     ThrowReleaseTimerFull      = 10.0f;
    constexpr uintptr_t WeaponAttackAnimation      = 0x11D;

    /**
     * Where a throw by hand is fired, see findings/throw.md §4 (GOG
     * database). PlayerCharacter::Update (0x0093E860) calls
     * Actor::HandlePostAnimationActions (__thiscall, no argument), which
     * fires the player's weapon when its animation releases it, at the
     * site below: on the main thread, before the AI threads that step
     * Havok run alongside the rendering.
     */
    constexpr uintptr_t PlayerPostAnimationCallSite = 0x0094380E;
    constexpr uintptr_t HandlePostAnimationActions  = 0x008BA600;

    /**
     * TESForm::GetFormByNumericID (cdecl, the form id, returns the form or
     * null), checked by its prologue. A form's id is at +0x0C. A
     * projectile's impacts are a BSSimpleList at +0x88 (item, next) of
     * Projectile::ImpactData whose first field is the reference hit, with
     * bHasImpacted at +0x90; the player's reference id is 0x14.
     */
    constexpr uintptr_t FormById              = 0x004839C0;
    constexpr uint8_t   FormByIdPrologue[]    = { 0x55, 0x8B, 0xEC, 0x51, 0xC7, 0x45, 0xFC, 0x00, 0x00, 0x00, 0x00,
                                                  0x83, 0x3D, 0xC0, 0x54, 0x1C };
    constexpr uintptr_t FormId                = 0x0C;
    constexpr uintptr_t ProjectileImpacts     = 0x88;
    constexpr uintptr_t ProjectileHasImpacted = 0x90;
    constexpr uint32_t  PlayerRefId           = 0x14;

    /**
     * FlameProjectile vtable entries (table 0x0108F2F4), both __thiscall:
     * Process3D (no argument) stores the flame's rotation relative to the
     * shooter's projectile node in Projectile::kFollowOffset (+0x94), and
     * UpdateProjectile (frame time) puts the flame at that node's world
     * translate and turned with it every frame before its target pick
     * (vtable +0x328, RunTargetPick). The node comes from the shooter's
     * GetProjectileNode (TESObjectREFR vtable slot, __thiscall without
     * arguments; Actor::GetProjectileNode 0x008BE0A0 returns the
     * first-person model's for the player). The shooter is at +0xFC
     * (Projectile::GetShooter 0x00874480). See findings/weapon.md §10.
     */
    constexpr uintptr_t FlameProcess3DSlot   = 0x0108F600;
    constexpr uintptr_t FlameProcess3D       = 0x009B3320;
    constexpr uintptr_t FlameUpdateSlot      = 0x0108F604;
    constexpr uintptr_t FlameUpdate          = 0x009B34C0;

    /**
     * BeamProjectile vtable entries (table 0x0108C3C4, same slots as the
     * flame's), both __thiscall: Process3D (no argument) stores the beam's
     * rotation relative to the shooter's projectile node in kFollowOffset,
     * and UpdateProjectile (frame time) puts the beam at that node's world
     * translate, and for the player turned with it, every frame until it
     * fades, at most 5 s. Lasers are beams. See findings/weapon.md §10.1.
     */
    constexpr uintptr_t BeamProcess3DSlot    = 0x0108C6D0;
    constexpr uintptr_t BeamProcess3D        = 0x00979140;
    constexpr uintptr_t BeamUpdateSlot       = 0x0108C6D4;
    constexpr uintptr_t BeamUpdate           = 0x00979330;
    constexpr uintptr_t ProjectileShooter    = 0xFC;
    // 32-bit JIP LN GameObjects.h Projectile and GameForms.h BGSProjectile.
    constexpr uintptr_t ShotWeapon           = 0xF8;
    constexpr uintptr_t ShotRange            = 0x14C;
    constexpr uintptr_t ShotFlags            = 0xC8;
    constexpr uintptr_t ShotPitch            = 0x24;
    constexpr uintptr_t ShotYaw              = 0x2C;
    constexpr uintptr_t ShotBaseFlags        = 0x60;
    constexpr uintptr_t ShotBaseKind         = 0x62;
    constexpr uintptr_t ShotBaseRange        = 0x6C;
    constexpr uintptr_t RefProjectileNodeSlot = 0x20C;

    /**
     * Player fields: first-person root (NiNode*) and whether the first-person
     * model is used (0) or the third-person one, as Fire reads it (0x00524D10).
     * Actor process (+0x68) and its virtual function telling whether the
     * weapon is out (HighProcess 0x00915D40, reads +0x135).
     */
    constexpr uintptr_t PlayerFirstPersonRoot = 0x694;
    constexpr uintptr_t PlayerThirdPerson     = 0x64B;
    constexpr uintptr_t ActorProcess          = 0x68;
    constexpr uintptr_t ProcessIsWeaponOutSlot = 0x454;

    /**
     * PlayerCharacter::GetLookingAtLocation, the point other actors look at
     * (Actor::ProcessTracking aims their look-at IK at it): __thiscall with
     * a NiPoint3* result on the stack (ret 4), returns the result. Its only
     * table entry, in the PlayerCharacter vtable, and the current view flag
     * it tests (b3rdPerson): in first person it gives the world position of
     * the first-person camera node (0x011E07D0), see findings/npc-gaze.md.
     */
    constexpr uintptr_t PlayerLookingAtSlot      = 0x0108ABD0;
    constexpr uintptr_t PlayerLookingAt          = 0x00952FF0;
    constexpr uintptr_t PlayerCurrentThirdPerson = 0x64A;

    /**
     * Equipped weapon: the process's virtual function at this slot returns
     * its inventory entry (HighProcess 0x008D81E0 reads +0x114), whose form
     * is at +0x08 (0x0044DDC0). The weapon's animation type is a byte at
     * +0xF4 (0x00446390); Fire treats 10 to 13 as thrown and placed weapons.
     */
    constexpr uintptr_t ProcessWeaponInfoSlot = 0x148;
    constexpr uintptr_t InventoryEntryForm    = 0x08;
    constexpr uintptr_t WeaponAnimationType   = 0xF4;
    constexpr int32_t   WeaponTypeHandToHand       = 0;

    /**
     * The player's process is a HighProcess. Its table, and the function in
     * the slot above (ProcessWeaponInfoSlot): Actor::CombatHit (call at
     * 0x00899D94) and Actor::ObjectHit (0x008AE705) take the attacker's
     * weapon from it, and use the game's fists when it gives none
     * (findings/melee.md §15).
     */
    constexpr uintptr_t HighProcessVtable           = 0x01087864;
    constexpr uintptr_t HighProcessCurrentWeapon    = 0x008D81E0;

    /**
     * Blood and impact of a hit, Actor::CreateBlood (__thiscall, damage and
     * HitData on the stack, ret 8) and Actor::CreateBloodOnWeapon (damage,
     * HitData and target, ret 0xC). Both read the attacker's current weapon,
     * not the hit's: CreateBlood takes the impact data set from it. When
     * Actor::HitMe cannot create 3D at once (ShouldQueue3DTask), it queues
     * them, and TaskQueueInterface::TaskUnpackFunc makes these two calls
     * later, after the hit (findings/melee.md §15.1). The game's fists are
     * the weapon form at FistsForm.
     */
    constexpr uintptr_t ActorCreateBlood            = 0x0088E8D0;
    constexpr uintptr_t ActorCreateBloodOnWeapon    = 0x0088FB00;
    constexpr uintptr_t QueuedCreateBloodSite       = 0x0087C105;
    constexpr uintptr_t QueuedCreateBloodOnWeaponSite = 0x0087C138;
    constexpr uintptr_t FistsForm                   = 0x011CA278;

    /**
     * Animation sequences, see findings/weapon.md. Every sequence an actor
     * plays starts in AnimData::MorphOrBlendToSequence (__thiscall on
     * AnimData with three stack arguments: sequence, 16-bit group ID,
     * sequence type; returns the sequence), called from these four sites.
     * It blends from the previous pose unless the byte at AnimData+0x120 is
     * set, which the game clears after each animation update. The player's
     * first-person AnimData is at +0x690 (PlayerCharacter::GetAnimation,
     * 0x00950A60). The low byte of a group ID indexes the group table
     * (0x011977D8): AimIS, AimISUp and AimISDown are 0x14 to 0x16.
     */
    constexpr uintptr_t PlaySequence             = 0x004949A0;
    constexpr uintptr_t PlaySequenceCallSites[]  = { 0x00494989, 0x004956FF, 0x00495E2A, 0x004973B4 };
    constexpr uintptr_t AnimDataSkipBlend        = 0x120;
    constexpr uintptr_t PlayerFirstPersonAnimData = 0x690;
    constexpr uint8_t   AnimGroupAimIS           = 0x14;
    constexpr uint8_t   AnimGroupAimISDown       = 0x16;

    /**
     * Nodes of the first-person model: the weapon, under the right hand, and
     * the muzzle and the ejection port in the weapon's model
     */
    constexpr char WeaponNodeName[]           = "Weapon";
    constexpr char ProjectileNodeName[]       = "ProjectileNode";
    constexpr char ProjectileNodeAltName[]    = "##ProjectileNode";
    constexpr char CasingNodeName[]           = "ShellCasingNode";

    /** Hand bones of the first-person skeleton (strings 0x010C4C40 and 0x010C4C20) */
    constexpr char LeftHandNodeName[]         = "Bip01 L Hand";
    constexpr char RightHandNodeName[]        = "Bip01 R Hand";
    /** Arm bones of an actor's skeleton, above the hands (strings 0x010203C4, 0x010203B4, 0x010203A0) */
    constexpr char LeftUpperArmNodeName[]     = "Bip01 L UpperArm";
    constexpr char LeftForearmNodeName[]      = "Bip01 L Forearm";
    constexpr char RightUpperArmNodeName[]    = "Bip01 R UpperArm";
    constexpr char RightForearmNodeName[]     = "Bip01 R Forearm";

    /**
     * The left forearm's twist bone, which carries the Pip-Boy, and the
     * Pip-Boy's screen geometry below it (FOPipboyManager::Initialize looks
     * for both names), see findings/weapon.md §6.3 and findings/pipboy.md.
     * A geometry's world bound is a pointer at NiAVObject+0x20 to its centre
     * and radius.
     */
    constexpr char LeftForeTwistNodeName[]    = "Bip01 L ForeTwist";
    constexpr char RightForeTwistNodeName[]   = "Bip01 R ForeTwist";
    constexpr char PipBoyScreenNodeName[]     = "pipboyscreen";
    constexpr char PipBoyScreenNodeAltName[]  = "pipboyscreen:0";
    constexpr uintptr_t ObjectWorldBound      = 0x20;

    /**
     * Skinned geometry: GetAsNiGeometry vtable slot (0x00E68810 returns this
     * in the NiTriShape vtable 0x0109D454, null for nodes), NiGeometry skin
     * instance, and the skin instance's data and bone array. The bone count
     * is in the skin data. See findings/weapon.md §5.
     */
    constexpr uintptr_t ObjectGetAsGeometrySlot = 0x18;
    constexpr uintptr_t GeometrySkinInstance  = 0xBC;
    constexpr uintptr_t SkinInstanceData      = 0x08;
    constexpr uintptr_t SkinInstanceBones     = 0x14;
    constexpr uintptr_t SkinDataBoneCount     = 0x44;

    /**
     * Skinned draws (findings/weapon.md §5.3, GOG database). The only call to
     * BSBatchRenderer::RenderPassImmediately_Skinned (__cdecl: render pass,
     * alpha test, alpha blend, draw mode; the pass's geometry at +0x00) is
     * in RenderPassImmediately 0x00B994F0. It sets each partition's bone
     * palette through the shader's SetupBoneMatrices, which calls
     * NiDX9Renderer::CalculateBoneMatrices 0x00E6FE30, and draws the
     * partition with NiDX9Renderer::Do_DrawPartition (__thiscall: buffer
     * data, partition, model data) at two sites. The palette is computed
     * from the bones' world transforms again only when the skin instance's
     * frame id differs from the renderer's.
     */
    constexpr uintptr_t RenderSkinnedPass         = 0x00B99110;
    constexpr uintptr_t RenderSkinnedPassCallSite = 0x00B99598;
    constexpr uintptr_t RenderPassGeometry        = 0x00;
    constexpr uintptr_t DrawPartition             = 0x00E6D310;
    constexpr uintptr_t DrawPartitionCallSites[]  = { 0x00B992E3, 0x00B99339 };
    constexpr uintptr_t SkinInstanceFrameId       = 0x18;

    /**
     * Dismemberment caps (GOG database, RenderPassImmediately_Skinned): the
     * skin instance's NiSkinPartition (+0x0C) holds the partition count and
     * array (44 bytes each). When the skin instance's GetRTTI (vtable slot
     * 0x08) gives BSDismemberSkinInstance's, its DismemberPartition array
     * (+0x38, 4 bytes each: enabled, state change, body part u16) runs
     * along it, and the game draws only enabled partitions. Body parts from
     * 100 on are the meat caps and the sections of a severed limb (NifTools
     * BSDismemberBodyPartType), which the cut would open the sleeves onto.
     */
    constexpr uintptr_t ObjectGetRttiSlot          = 0x08;
    constexpr uintptr_t DismemberSkinInstanceRtti  = 0x011F49D8;
    constexpr uintptr_t SkinInstancePartition      = 0x0C;
    constexpr uintptr_t SkinPartitionCount         = 0x08;
    constexpr uintptr_t SkinPartitionArray         = 0x0C;
    constexpr uintptr_t SkinPartitionSize          = 44;
    constexpr uintptr_t DismemberPartitions        = 0x38;
    constexpr uintptr_t DismemberPartitionSize     = 4;
    constexpr uintptr_t DismemberPartitionBodyPart = 0x02;
    constexpr uint16_t  FirstCapBodyPart           = 100;

    /**
     * NiDX9Renderer: its Direct3D device and m_kViewProj (D3DMATRIX), the
     * product of the view and projection Do_SetCameraData (0x00E6C780)
     * builds for the camera. The view is relative to NiRenderer::kPosAdjust,
     * the camera's position, which the positions drawn are relative to too
     * (CalculateBoneMatrices subtracts it from the bone palette).
     */
    constexpr uintptr_t RendererDevice            = 0x288;
    constexpr uintptr_t RendererViewProj          = 0xA00;
    constexpr uintptr_t RendererPosAdjust         = 0x011F474C;

    // 1.4.0.525 NiTriBasedGeomData layouts. The two concrete vtables
    // distinguish indexed faces from strips before their tail is read.
    constexpr uintptr_t TriShapeDataVtable     = 0x0109DAC4;
    constexpr uintptr_t TriStripsDataVtable    = 0x0109D8AC;
    constexpr uintptr_t GeometryShaderProperty = 0xA8;
    constexpr uintptr_t BsShaderType           = 0x1C;
    constexpr uintptr_t GeometryAlphaProperty  = 0x9C;
    constexpr uintptr_t AlphaPropertyFlags     = 0x18;
    constexpr uintptr_t GeometryTriangleCount  = 0x40;
    constexpr uintptr_t ShapeIndexCount        = 0x44;
    constexpr uintptr_t ShapeIndexData         = 0x48;
    constexpr uintptr_t StripCount             = 0x44;
    constexpr uintptr_t StripLengths           = 0x48;
    constexpr uintptr_t StripIndexData         = 0x4C;

    /** NiGeometryData: vertex count (u16) and model-space positions (NiPoint3) */
    constexpr uintptr_t GeometryDataVertexCount   = 0x08;
    constexpr uintptr_t GeometryDataVertices      = 0x20;

    /**
     * NiGeometry's NiMaterialProperty (m_kProperties at +0x9C, its material
     * at +0x08) and the material's emittance multiplier (m_fEmitMult, read by
     * NiMaterialProperty::LoadBinary 0x00A75790). With HDR on, the
     * no-lighting shader multiplies the emittance by it
     * (BSShaderNoLighting::SetupGeometryConstants_MaterialColor 0x00BC6FE0).
     */
    constexpr uintptr_t GeometryMaterial          = 0xA4;
    constexpr uintptr_t MaterialEmitMult          = 0x40;

    /**
     * NiAVObject transforms: parent, local rotation (row-major 3x3),
     * translation and scale, and world transform. The local scale is the
     * float NiAVObject::SetLocalScale (0x00440490, `fstp [eax+0x64]`) writes.
     */
    constexpr uintptr_t ObjectParent          = 0x18;
    constexpr uintptr_t ObjectLocalRotation   = 0x34;
    constexpr uintptr_t ObjectLocalTranslation = 0x58;
    constexpr uintptr_t ObjectLocalScale      = 0x64;
    constexpr uintptr_t ObjectWorldRotation   = 0x68;
    constexpr uintptr_t ObjectWorldTranslation = 0x8C;
    constexpr uintptr_t ObjectWorldScale      = 0x98;

    /**
     * Size of the world transform above (rotation, translation and scale,
     * from ObjectWorldRotation to the end of ObjectWorldScale) and of the
     * world bound ObjectWorldBound points to (centre and radius).
     */
    constexpr size_t    ObjectWorldTransformSize = 0x34;
    constexpr size_t    BoundSize             = 0x10;

    /**
     * The instructions that end the buffer flags of every game sound before
     * IDirectSound8::CreateSoundBuffer: `or reg, 2A0h` (CTRLFX, CTRLVOLUME,
     * CTRLFREQUENCY) in BSWin32GameSound::Open, OpenOgg, Copy and
     * PrepareReverb. Their flags hold no focus flag, so DirectSound silences
     * the sounds while another window has the focus. See findings/audio.md §4.
     */
    constexpr uintptr_t SoundFlagsOpen          = 0x00AEB943;
    constexpr uintptr_t SoundFlagsOpenOgg       = 0x00AEC4B0;
    constexpr uintptr_t SoundFlagsCopy          = 0x00AF08C6;
    constexpr uintptr_t SoundFlagsPrepareReverb = 0x00AF1643;

    constexpr uint8_t SoundFlagsOrEcx[] = { 0x81, 0xC9, 0xA0, 0x02, 0x00, 0x00 };
    constexpr uint8_t SoundFlagsOrEdx[] = { 0x81, 0xCA, 0xA0, 0x02, 0x00, 0x00 };

    /**
     * BSWin32Audio::Shutdown (0x00AEA4D0) clears bInitialized, then
     * BSAudio::Shutdown asks the audio thread to end and waits for it without
     * a limit. BSAudioManager::ComposeMessage drops every message once
     * bInitialized is clear, so with bMultiThreadAudio the game never exits.
     * BSAudio::Shutdown clears the flag itself after the wait.
     */
    constexpr uintptr_t AudioShutdownClearInitialized = 0x00AEA4DC;
    constexpr uint8_t   AudioShutdownClearInitializedCode[] = { 0xC6, 0x40, 0x05, 0x00 };

    /**
     * FaderManager::CreateFader (0x00700990) scales the screen's width and
     * height by 0.5 for the fader quad's half extents:
     * fmul qword ptr [0x01011588] after GetScreenWidth and GetScreenHeight
     */
    constexpr uintptr_t FaderHalfWidth  = 0x00700AB2;
    constexpr uintptr_t FaderHalfHeight = 0x00700ACC;
    constexpr uint8_t   FaderHalfExtentCode[] = { 0xDC, 0x0D, 0x88, 0x15, 0x01, 0x01 };

    /**
     * BSUtilities::ReflectCameraAboutArbitraryPlane (__cdecl: camera, plane,
     * reflected camera) mirrors a camera about a water plane for the water
     * reflections. It negates the up axis and copies the camera's frustum.
     * Called by TESWaterSystem::MTSetupSelectiveReflectionTexture,
     * MTSetupWorldReflectionTexture and MTSetupSkyReflectionTexture.
     */
    constexpr uintptr_t ReflectCameraAboutPlane = 0x00C4BF40;
    constexpr uintptr_t ReflectCameraCallSites[] = { 0x004E9E2D, 0x004EAB27, 0x004EB098 };

    /**
     * BSShaderManager::fTimers: the shader timers, set once per frame by
     * BSShaderManager::UpdateTimers (0x0086F330, from OnIdle). Entry 1 is
     * the frame's time step, which BSShaderManager::GetTimer(true) returns:
     * the water noise scroll, the water displacement simulation and the
     * ripple timer of the water pass add it each time they run.
     */
    constexpr uintptr_t ShaderTimeStep    = 0x011F9410;
    constexpr uintptr_t ShaderGetTimer    = 0x00452E70;
    constexpr uint8_t   ShaderGetTimerCode[] = {
      0x55, 0x8B, 0xEC, 0x0F, 0xB6, 0x45, 0x08, 0xF7, 0xD8, 0x1B, 0xC0,
      0xF7, 0xD8, 0xD9, 0x04, 0x85, 0x0C, 0x94, 0x1F, 0x01, 0x5D, 0xC3 };

    /**
     * Work of the world render that follows the frame's time or does not
     * depend on the view, see findings/stereo-passes.md. The world is drawn
     * for each eye and for a scope's lens; the passes after the left eye's
     * see no time passing and skip that work:
     * - BSFadeNode::OnVisible (0x00B4E490) fades a node in or out by the game
     *   timer's step (float at AppTimer + TimerStepAfterMultiplier), read by
     *   the 6-byte fld instructions at FadeStepReadSites;
     * - Main::Swap adds BSTimer::GetRealTimeSeconds (__thiscall on the timer,
     *   returns a float) to the time the black loading fader has been shown,
     *   at SwapFaderTimeCallSite, and takes a screenshot when its key is
     *   pressed (ScreenShot::TakeScreenShot, __cdecl: name) at
     *   SwapScreenshotCallSite;
     * - TESWaterSystem::UpdateWaterSystem (0x004E1BC0) calls
     *   UpdateActorsInWater, which keeps each wading actor's last position,
     *   and UpdateWaterSounds (both __thiscall on the water system);
     * - TESWaterSystem::UpdateWaterDisplacementSimulation (0x004E8EC0) draws
     *   the wading stencil (RenderDisplacementWaterStencil, __thiscall), adds
     *   each wading actor's offsets to two arrays (BSSimpleArray::Add,
     *   __thiscall: item) and runs the displacement effect, which applies
     *   the wading force and empties the arrays (ImageSpaceManager::
     *   RenderEffect, __thiscall: effect, renderer, two textures, parameter,
     *   flag);
     * - TESWaterSystem::UpdateWaterNoise (0x004E3D60) draws each water type's
     *   noise normal map with ImageSpaceManager::RenderEffect_2 (same
     *   arguments).
     */
    constexpr uintptr_t TimerStepAfterMultiplier      = 0x0C;
    constexpr uintptr_t FadeStepReadSites[]           = { 0x00B4E4DB, 0x00B4E85E, 0x00B4E945 };
    constexpr uint8_t   FadeStepRead[]                = { 0xD9, 0x05, 0xA0, 0x63, 0x1F, 0x01 };
    constexpr uintptr_t SwapFaderTimeCallSite         = 0x008700D2;
    constexpr uintptr_t TimerRealTimeSeconds          = 0x007013E0;
    constexpr uintptr_t SwapScreenshotCallSite        = 0x00870545;
    constexpr uintptr_t TakeScreenshot                = 0x00878860;
    constexpr uintptr_t WaterActorsCallSite           = 0x004E1FEC;
    constexpr uintptr_t WaterUpdateActors             = 0x004E8A00;
    constexpr uintptr_t WaterSoundsCallSite           = 0x004E1FFC;
    constexpr uintptr_t WaterUpdateSounds             = 0x004E6A80;
    constexpr uintptr_t WaterDisplaceStencilCallSite  = 0x004E8F49;
    constexpr uintptr_t WaterDisplaceStencil          = 0x004E9550;
    constexpr uintptr_t WaterDisplaceAddCallSites[]   = { 0x004E93AC, 0x004E93BD };
    constexpr uintptr_t SimpleArrayAdd                = 0x006DB840;
    constexpr uintptr_t WaterDisplaceRenderCallSite   = 0x004E9424;
    constexpr uintptr_t ImageSpaceRenderEffect        = 0x00B97550;
    constexpr uintptr_t WaterNoiseRenderCallSite      = 0x004E43FD;
    constexpr uintptr_t ImageSpaceRenderEffect2       = 0x00B975F0;

    /**
     * FaderManager::kFaders: three entries of 0x1C bytes, the black fader
     * below the menus, the black one above them and the white one. An entry
     * is shown while its root node (+0x10) is set; the alpha (float) is at
     * +0x14. See findings/render.md, faders.
     */
    constexpr uintptr_t FaderTable       = 0x011D8828;
    constexpr uint32_t  FaderCount       = 3;
    constexpr uint32_t  FaderStride      = 0x1C;
    constexpr uint32_t  FaderRoot        = 0x10;
    constexpr uint32_t  FaderAlpha       = 0x14;
    constexpr uint32_t  FaderWhite       = 2;

    /**
     * The game's heap, MemoryManager (singleton 0x011F6238 through
     * MemoryManager::GetSingleton), see findings/performance.md (D7).
     * Every function is __thiscall on the manager, 16-byte aligned, and
     * starts with push ebp; mov ebp, esp; sub esp, imm8 (6 bytes, no
     * relative address), then stores ECX. Allocate(size) takes pools of up
     * to 596 bytes, then the heap of the thread's memory context.
     * Deallocate(block) and Size(block) find the owner from the address
     * (pool by the address's top byte, then heap, then the C runtime).
     * Both Reallocate functions (0x00AA4150, 0x00AA4200) and the aligned
     * allocator (0x00C74EA0) go through these three by direct calls;
     * MemoryPool::Free and GetHeapForPointer have no other callers.
     */
    constexpr uintptr_t HeapAllocateBlock          = 0x00AA3E40;
    constexpr uint8_t   HeapAllocateBlockStart[]   = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x3C, 0x89, 0x4D };
    constexpr uintptr_t HeapFreeBlock              = 0x00AA4060;
    constexpr uint8_t   HeapFreeBlockStart[]       = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14, 0x89, 0x4D };
    constexpr uintptr_t HeapBlockSize              = 0x00AA44C0;
    constexpr uint8_t   HeapBlockSizeStart[]       = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x18, 0x89, 0x4D };
    constexpr size_t    HeapFunctionFrameLength    = 6;

    /**
     * C runtime double fabs (_fabs): sets the x87 control word with
     * __ctrlfp before and after masking the sign. The profile names it the
     * caller of __ctrlfp (0x00ED5ABB); _floor and _ceil never reach it.
     */
    constexpr uintptr_t CrtFabs = 0x00EC6CDE;
    constexpr uint8_t   CrtFabsStart[] = { 0x8B, 0xFF, 0x55, 0x8B, 0xEC, 0x51, 0x51 };

    /**
     * Small math functions of the game, replaced by VrFastMath (names from
     * the GOG database, findings/engine-optimizations.md section 10). Each
     * is a plain MSVC function that starts with push ebp / mov ebp, esp, so
     * the first eight bytes tell a plugin's rewrite from the original.
     */
    constexpr uintptr_t PointConstruct     = 0x00416870;
    constexpr uintptr_t PointAdd           = 0x00439E90;
    constexpr uintptr_t PointSubtract      = 0x00439EF0;
    constexpr uintptr_t PointScale         = 0x004A3760;
    constexpr uintptr_t MatrixPoint        = 0x004B4500;
    constexpr uintptr_t MatrixMatrix       = 0x0043F8D0;
    constexpr uintptr_t TransformTransform = 0x0062C250;

    constexpr uint8_t   PointConstructStart[]     = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B };
    constexpr uint8_t   PointAddStart[]           = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x89, 0x4D };
    constexpr uint8_t   PointSubtractStart[]      = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x89, 0x4D };
    constexpr uint8_t   PointScaleStart[]         = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0xD9, 0x45 };
    constexpr uint8_t   MatrixPointStart[]        = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x89, 0x4D };
    constexpr uint8_t   MatrixMatrixStart[]       = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x28, 0x56, 0x57 };
    constexpr uint8_t   TransformTransformStart[] = { 0x55, 0x8B, 0xEC, 0x81, 0xEC, 0x80, 0x00, 0x00 };

    /**
     * Also replaced by VrFastMath: ShadowSceneLight::BoundWithinLightFrustum
     * (thiscall, bound, retn 4; planes at this + 0x144, mask at + 0x1A4),
     * and the C runtime's __CIsqrt (st0) and _sqrt (cdecl). The C runtime
     * functions do not start with a frame; their first eight bytes hold a
     * call, which pins the code as well.
     */
    constexpr uintptr_t LightFrustumBound  = 0x00B9BBB0;
    constexpr uintptr_t CrtCiSqrt          = 0x00EC6040;
    constexpr uintptr_t CrtSqrt            = 0x00EC6054;

    constexpr uint8_t   LightFrustumBoundStart[]  = { 0x53, 0x55, 0x8B, 0x6C, 0x24, 0x0C, 0x56, 0x57 };
    constexpr uint8_t   CrtCiSqrtStart[]          = { 0x83, 0xEC, 0x0C, 0xDD, 0x14, 0x24, 0xE8, 0xBD };
    constexpr uint8_t   CrtSqrtStart[]            = { 0x8D, 0x54, 0x24, 0x04, 0xE8, 0x68, 0xC7, 0x00 };

    /**
     * NiPoint3::operator*(NiPoint3) (dot product, 247 callers),
     * NiPlane::Distance(point) and NiBound::WhichSide(plane), all thiscall
     * with one stack argument and the float result in st0 (WhichSide: 0
     * across, 1 positive side, 2 negative side, in eax).
     */
    constexpr uintptr_t PointDot           = 0x004B6190;
    constexpr uintptr_t PlaneDistance      = 0x004B6160;
    constexpr uintptr_t BoundWhichSide     = 0x004B6100;

    constexpr uint8_t   PointDotStart[]           = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D };
    constexpr uint8_t   PlaneDistanceStart[]      = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D };
    constexpr uint8_t   BoundWhichSideStart[]     = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D };

    /** NiBound::Merge(other), thiscall, retn 4 */
    constexpr uintptr_t BoundMerge         = 0x00A7F3F0;
    constexpr uint8_t   BoundMergeStart[]         = { 0x83, 0xEC, 0x20, 0x56, 0x8B, 0xF1, 0xD9, 0x06 };

    /**
     * Two one-field getters the profiles show among the hottest blocks
     * (MobileObject::GetCurrentAIProcess returns [this+0x68],
     * BaseProcess::GetProcessLevel returns [this+0x28]). Both are the
     * unoptimised MSVC form: frame, ecx stored to the stack and reloaded.
     * The 13 bytes are the whole body up to the field's load.
     */
    constexpr uintptr_t CurrentProcessGetter = 0x008D8520;
    constexpr uintptr_t ProcessLevelGetter   = 0x0045CD60;

    /**
     * NiPointer::operator-> (6,744 callers): returns [this], same unoptimised
     * form as the getters above; the 12 bytes reach the load.
     */
    constexpr uintptr_t PointerDereference = 0x00559450;
    constexpr uint8_t   PointerDereferenceStart[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x45, 0xFC, 0x8B, 0x00 };

    constexpr uint8_t   CurrentProcessGetterStart[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x45, 0xFC, 0x8B, 0x40, 0x68 };
    constexpr uint8_t   ProcessLevelGetterStart[]   = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x45, 0xFC, 0x8B, 0x40, 0x28 };

    /** State of the VATS camera, 0 when VATS is not running */
    constexpr uintptr_t VatsCameraState = 0x011F2258;

    /**
     * Visibility pre-pass of Main::OnIdle, before Main::Swap ("Multibound
     * Culling and Occlusion" in the Xbox build): calls to
     * ShadowSceneNode::UpdateOcclusionPlaneVisibility and
     * TES::UpdateMultiBoundVisibility, both __thiscall with the world camera
     * as their only stack argument. They cull the multibound groups of
     * objects, the terrain and the interior rooms against that camera for the
     * whole frame, see findings/render.md.
     */
    constexpr uintptr_t OcclusionPlaneVisibilityCallSite = 0x0086EBF5;
    constexpr uintptr_t OcclusionPlaneVisibility         = 0x00B5AC90;
    constexpr uintptr_t MultiBoundVisibilityCallSite     = 0x0086EC18;
    constexpr uintptr_t MultiBoundVisibility             = 0x0045B070;

    /**
     * Call to PlayerCharacter::FocusOnActor in the dialogue menu's update,
     * and the function: __thiscall (actor, float blend, bool skipTurn). It
     * zooms on the speaker and, unless skipTurn is set, turns the player
     * towards the speaker's head. This is the only call that turns, see
     * findings/camera.md, dialogue.
     */
    constexpr uintptr_t FocusOnActorTurnCallSite = 0x00762F85;
    constexpr uintptr_t FocusOnActor             = 0x00953060;

    /**
     * TESObjectREFR::Get3D, virtual, __thiscall without arguments, returns
     * the reference's NiAVObject* or null when it is not loaded. FocusOnActor
     * calls it on the speaker (call [vtable+0x1D0] at 0x009531F5) and looks
     * for the head under it by these names, see findings/hud.md, dialogue
     * panel.
     */
    constexpr uintptr_t RefGet3DSlot = 0x1D0;
    constexpr char HeadNodeName[]        = "Bip01 Head";
    constexpr char SpeakerNodeName[]     = "Bip01 Speaker";

    /**
     * The other calls to the same thunk. The interface keeps its own gamepad
     * flag, which hides the menu cursor: InterfaceManager::Update and the
     * InterfaceManager setup set it, and the start menu builds its entries
     * from a direct check.
     */
    constexpr uintptr_t XInputInterfaceUpdateCallSite = 0x0070C525;
    constexpr uintptr_t XInputInterfaceSetupCallSite  = 0x00709FFB;
    constexpr uintptr_t XInputStartMenuCallSite       = 0x007D4399;

    /**
     * InterfaceManager::Update shows a message box when its gamepad flag
     * changes: sLostController when the pad goes away, sControllerOption
     * when one appears. Both are calls to ShowMessageBox (__cdecl, the
     * caller pops the arguments, the result is unused).
     */
    constexpr uintptr_t ShowMessageBox                 = 0x00703E80;
    constexpr uintptr_t PadLostMessageCallSite         = 0x0070C5AA;
    constexpr uintptr_t PadConnectedMessageCallSite    = 0x0070C5E2;

    /**
     * After a change of that flag, InterfaceManager::Update walks every menu
     * tile (FUN_00719580, reached through FUN_00719630) and compares each
     * tile's name with "xbox_button" and "PCShortcutLabel" through a __cdecl
     * strcmp wrapper. The name of a tile without one is a null pointer, which
     * the game never checks.
     */
    constexpr uintptr_t StringCompare                  = 0x00408B20;
    constexpr uintptr_t TileNameButtonCompareCallSite  = 0x007195D1;
    constexpr uintptr_t TileNameLabelCompareCallSite   = 0x007195EB;

    /**
     * InterfaceManager::Has360Controller, __cdecl without arguments: the
     * interface's gamepad flag, unless bDisable360Controller is set. These
     * calls only choose what the player reads, the others also choose how a
     * menu reacts to its input: the _Has360Controller trait (button icons or
     * keyboard shortcuts), the _360Controller trait of those tiles, the names
     * of the controls in messages, the help pages of the Xbox or the PC
     * manual (help menu, tutorial menu) and the label of the Stats limb mode.
     */
    constexpr uintptr_t Has360Controller               = 0x004B71D0;
    constexpr uintptr_t GamepadTraitCallSite           = 0x0071966F;
    constexpr uintptr_t GamepadTileTraitCallSite       = 0x007195FC;
    constexpr uintptr_t ControlNameCallSite            = 0x007039F3;
    constexpr uintptr_t HelpManualCallSite             = 0x007D090E;
    constexpr uintptr_t TutorialManualCallSite         = 0x007E8A05;
    constexpr uintptr_t StatsLimbLabelCallSite         = 0x007DF6CD;

    /**
     * isInStartMenu, __cdecl without arguments: true while the main menu is
     * shown (StartMenu exists without its in-game flag, so not the pause
     * menu). Checked against its first bytes before it is called.
     */
    constexpr uintptr_t IsInStartMenu = 0x0070EDF0;
    constexpr uint8_t   IsInStartMenuPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x83, 0x3D, 0xC0, 0xAA, 0x1D, 0x01, 0x00 };

    /**
     * The interface scene graph is culled into the shader accumulator after
     * the tile updates, which rewrite the nodes' app-culled flags from the
     * tiles' visible values. In game, the world render prepares it early:
     * it updates the tiles and calls MTRenderManager::AddAccumTask
     * (__thiscall, nine stack arguments), which culls on a worker thread
     * that RenderInterface waits for. Otherwise RenderInterface updates the
     * tiles and culls itself (__cdecl, three arguments: camera, scene graph,
     * culling data). RenderScene then draws the accumulated geometry.
     */
    constexpr uintptr_t InterfaceAccumTaskCallSite = 0x00713F97;
    constexpr uintptr_t AddAccumTask               = 0x00BA3390;
    constexpr uintptr_t InterfaceCullCallSite = 0x007136B7;
    constexpr uintptr_t InterfaceCull         = 0x00B6BEE0;

    /**
     * Returns true while the Pip-Boy is opening or open (InterfaceManager+0x4BC
     * is 2 or 3), __cdecl without arguments, see findings/pipboy.md. Checked
     * against its first bytes before it is called.
     */
    constexpr uintptr_t IsPipBoyShown = 0x00705A00;
    constexpr uint8_t   IsPipBoyShownPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0xE8, 0x07, 0x18, 0xDB, 0xFF, 0x85, 0xC0, 0x74, 0x42 };

    /**
     * The Pip-Boy's state machine, InterfaceManager+0x4BC: 0 closed, 1 open
     * requested, 2 raising the arm, 3 open, 4 close requested, 5 lowering
     * the arm. InterfaceManager::OpenPipboy (__thiscall: callback, menu to
     * open, 0 keeps the last tab) checks that the player may open it and
     * moves 0 to 1. InterfaceManager::Update steps the machine. Names from
     * the Xbox 360 build in IDA, see findings/pipboy.md §1. OpenPipboy is
     * checked against its first bytes before it is called. The VR layer
     * does not call ClosePipboy (0x0070F690): see findings/pipboy.md §3.5.
     */
    constexpr uintptr_t InterfacePipBoyState = 0x4BC;
    constexpr uintptr_t OpenPipBoy           = 0x0070F4E0;
    /** The game's Pip-Boy control, on release, while the state is 0 (InterfaceManager::Update) */
    constexpr uintptr_t PipBoyControlOpenCallSite = 0x0070E913;
    constexpr uint8_t   OpenPipBoyPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x56, 0x89, 0x4D, 0xFC,
                                                 0x6A, 0x04, 0x8B, 0x0D, 0x3C, 0xEA, 0x1D, 0x01 };

    /**
     * The fPlayerPipBoyLightTimer game setting (Setting object, float value
     * at SettingValue, 0.8 s by default): PlayerCharacter::UpdateMenuModeButton
     * (0x009673D0) switches the Pip-Boy light once the Pip-Boy control has
     * been held longer than this, and its release then does not open the
     * Pip-Boy, see findings/pipboy.md §6. The checked bytes are where the
     * function tests the control's release and reads the setting.
     */
    constexpr uintptr_t PipBoyLightTimerSetting  = 0x011CD098;
    constexpr uintptr_t PipBoyLightTimerReadSite = 0x00967411;
    constexpr uint8_t   PipBoyLightTimerRead[] = {
      0x6A, 0x02, 0x6A, 0x0E, 0x8B, 0x4D, 0xF0, 0xE8, 0x43, 0xD2, 0x0B, 0x00, 0x85, 0xC0, 0x74, 0x2D,
      0xB9, 0x98, 0xD0, 0x1C, 0x01, 0xE8, 0xF5, 0xC9, 0xA9, 0xFF,
    };

    /**
     * The two waits on the arm animation in InterfaceManager::UpdatePipboy
     * (0x0070EE80), see findings/pipboy.md §3.6.
     *
     * Raising (state 2): Animation::GetGroupAction (__thiscall on the
     * first-person AnimData, section; returns the section's action from
     * AnimData+0x5C) is called with the left arm section. At AGA_STOP the
     * game snaps the arm to the group's stop key itself, from the current
     * sequence's offset (NiControllerSequence+0x48), and opens the menus.
     *
     * Lowering (state 5): PlayerCharacter::IsPipboyActive (__thiscall on the
     * player) stays true while the left arm section plays the PipBoy or
     * PipBoyChild group. Animation::ClearGroup (__thiscall: section, blend
     * time) stops that section's sequence.
     *
     * The AnimData holds each section's group ID (16 bits, 0xFF when none)
     * at +0x4C and its current sequence at +0xE0.
     */
    constexpr uintptr_t PipBoyRaiseWaitCallSite  = 0x0070F0A4;
    constexpr uintptr_t AnimGetGroupAction       = 0x0070F490;
    constexpr uintptr_t PipBoyLowerWaitCallSite  = 0x0070F3DA;
    constexpr uintptr_t IsPipBoyActive           = 0x00967AE0;
    constexpr uintptr_t AnimClearGroup           = 0x00496080;
    constexpr uint8_t   AnimClearGroupPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x89, 0x4D, 0xF8, 0x8B, 0x45, 0x08 };
    constexpr uintptr_t AnimDataSectionGroups    = 0x4C;
    constexpr uintptr_t AnimDataSectionSequences = 0xE0;
    constexpr uintptr_t SequenceOffset           = 0x48;
    constexpr int32_t   AnimSectionLeftArm       = 2;
    constexpr uint32_t  AnimActionStop           = 1;
    constexpr uint8_t   AnimGroupPipBoy          = 0xE2;
    constexpr uint8_t   AnimGroupPipBoyChild     = 0xF0;

    /**
     * Drawing and holstering the weapon, see findings/weapon.md §7.
     *
     * Actor::PickAnimations (0x00895110) plays the Equip or Unequip group on
     * the weapon section when the actor wants the weapon drawn and it is not,
     * or the reverse, and sets the matching anim action (0 or 1). On a later
     * frame it calls Animation::GetGroupAction with the weapon section at
     * this site, and once the action is at least AGA_STOP the process marks
     * the weapon drawn or holstered and places it (ForceWeaponDrawnSheathed).
     * For the player this is the third-person AnimData; its actor is at +0x04.
     *
     * Actor::SetWantWeaponDrawn (__thiscall, bool) and GetWantWeaponDrawn
     * (__thiscall, returns bool). PlayerCharacter::Update holsters the weapon
     * at the second site when the ready/reload control is held long enough.
     * PlayerCharacter::SetControlsDisabled holsters it while the fighting
     * control (0x08) is disabled.
     */
    constexpr uintptr_t EquipWaitCallSite        = 0x0089606E;
    constexpr uintptr_t HolsterInputCallSite     = 0x00940C05;
    constexpr uintptr_t SetWantWeaponDrawn       = 0x008A6840;
    constexpr uint8_t   SetWantWeaponDrawnPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x56, 0x89, 0x4D, 0xF0 };
    constexpr uintptr_t GetWantWeaponDrawn       = 0x008A6970;
    constexpr uint8_t   GetWantWeaponDrawnPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC };
    constexpr uintptr_t AnimDataActor            = 0x04;
    constexpr int32_t   AnimSectionWeapon        = 4;
    constexpr uint8_t   AnimGroupEquip           = 0x18;
    constexpr uint8_t   AnimGroupUnequip         = 0x19;
    constexpr uint8_t   ControlFighting          = 0x8;

    /**
     * MiddleHighProcess::SitOrSleep (0x009213E0) runs while the process has
     * a furniture (+0x140). It first holsters the weapon (call 0x00921476)
     * and only starts sitting once it is holstered, so the sit state is
     * still 0 while the actor walks up to the furniture.
     */
    constexpr uintptr_t ProcessFurniture         = 0x140;

    /**
     * Main's copy of the bStaticMenuBackground:Display setting, a bool read
     * once at startup (stored at 0x0086E123). While it is set, opening most
     * menus renders the world once, blurred by an image space modifier, into
     * a background texture that every frame then shows instead of the world.
     * The menu background update reads it at the checked site.
     */
    constexpr uintptr_t StaticMenuBackground = 0x011DEA28;
    constexpr uintptr_t StaticMenuBackgroundReadSite = 0x0086F4D5;
    constexpr uint8_t   StaticMenuBackgroundRead[] = { 0x0F, 0xB6, 0x15, 0x28, 0xEA, 0x1D, 0x01 };

    /**
     * Menus with a 3D scene of their own (lockpicking, casino games, ...),
     * see findings/menu-scenes.md. The game draws them in Main::Swap's menu
     * branch, which renders the frozen menu background instead of the world
     * and is not taken while the static background is off. That branch's
     * dispatch function checks each menu with IsMenuActive (__cdecl, menu id
     * and 0, returns a bool) and calls the menu's scene render (__cdecl
     * without arguments). Each entry starts at the menu's check
     * (push 0 / push id / call IsMenuActive / ... / call render).
     */
    constexpr uintptr_t IsMenuActive = 0x00702680;

    struct MenuScene {
      uintptr_t checkSite;
      uint32_t  menuId;
      uintptr_t render;
    };

    constexpr uintptr_t MenuSceneActiveCallOffset = 0x07;
    constexpr uintptr_t MenuSceneRenderCallOffset = 0x16;

    /** Surgery, LockPick, SlotMachine, BlackJack, Roulette, Caravan, LoveTester, SPECIALBook */
    constexpr MenuScene MenuScenes[] = {
      { 0x0087299C, 0x41E, 0x00709AE0 },
      { 0x008729B7, 0x3F6, 0x00709AF0 },
      { 0x008729D2, 0x438, 0x00709B00 },
      { 0x008729ED, 0x439, 0x00709B10 },
      { 0x00872A08, 0x43A, 0x00709B20 },
      { 0x00872A23, 0x43B, 0x00709B30 },
      { 0x00872A3E, 0x432, 0x007948D0 },
      { 0x00872AAD, 0x424, 0x007C9CA0 },
    };

    /**
     * Lockpicking scene. LockPickMenu's setup (0x0078E1C0) attaches
     * LockInterface01.NIF and BobbyPin01.NIF to the NiNode* held here. The
     * lock model has a soft dark disc under its frame, a NiTriStrips named
     * "shadow", that darkens the frozen menu background around the lock.
     */
    /**
     * Rendered menus other than the Pip-Boy (character creation, see
     * findings/menu-scenes.md). The rendered-menu render (0x008707C0) draws
     * the current rendered menu's model, such as the Reflectron of the
     * character creation, with the menu's own camera through
     * DrawWorld_DrawRenderedMenuParent (__thiscall on Main, no arguments,
     * returns at once for the Pip-Boy or without a rendered menu). Main is
     * the object held at MainSingleton. GetCurrentRenderedMenu and GetPipBoy
     * are __cdecl without arguments and return a FORenderedMenu*.
     */
    constexpr uintptr_t MainSingleton              = 0x011DEA0C;
    constexpr uintptr_t MainWindow                 = 0x8;
    constexpr uintptr_t RenderedMenuParentCallSite = 0x00870967;
    constexpr uintptr_t DrawRenderedMenuParent     = 0x00875BF0;
    constexpr uintptr_t GetCurrentRenderedMenu     = 0x00707AD0;
    constexpr uintptr_t GetPipBoy                  = 0x00705990;

    /**
     * UpdateOffscreenInterface (0x00871A50) calls the rendered menu's Draw
     * only when IsPipBoyOpen (in a rendered menu, call at 0x00871B92) and
     * either the rendered menu's own menu is the top menu
     * (IsRenderedMenuOnTop, __cdecl, read only, call at 0x00871B3D) or a
     * message, quantity or computers menu has a tile (GetMenuTile, __cdecl
     * menu id, calls at 0x00871B4E, 0x00871B5F, 0x00871B70). Closing a
     * terminal frees the computers menu's tiles while the rendered menu is
     * still current: that gate keeps them from being drawn. Read in the GOG
     * executable, whose code addresses are the Steam build's.
     */
    constexpr uintptr_t IsRenderedMenuOnTop        = 0x00707B30;
    constexpr uintptr_t GetMenuTile                = 0x00A09030;
    constexpr uint32_t  MessageMenuId              = 0x3E9;
    // 1.4.0.525 BarterMenu::UpdateLists populates +A8 from the
    // player and +D8 from the vendor. DoGamepad changes the active list.
    constexpr uint32_t BarterMenuId = 0x41D;
    constexpr uintptr_t BarterInstance = 0x011D8FA4;
    constexpr uintptr_t BarterGamepad = 0x0072F4B0;
    constexpr uintptr_t BarterSellList = 0xA8;
    constexpr uintptr_t BarterBuyList = 0xD8;
    constexpr uintptr_t BarterActiveList = 0x108;
    // ContainerMenu::UpdateLists, DoGamepad and HandleMouseover, 1.4.0.525.
    constexpr uint32_t ContainerMenuId = 0x3F0;
    constexpr uintptr_t ContainerInstance = 0x011D93F8;
    constexpr uintptr_t ContainerGamepad = 0x0075D250;
    constexpr uintptr_t ContainerPlayerList = 0x98;
    constexpr uintptr_t ContainerOtherList = 0xC8;
    constexpr uintptr_t ContainerActiveList = 0xF8;
    constexpr uint32_t  DialogMenuId               = 1009;
    constexpr uint32_t  QuantityMenuId             = 0x3F8;
    constexpr uint32_t  ComputersMenuId            = 0x423;

    /**
     * The rendered-menu render then draws the menu's screen, such as the
     * Reflectron's with the menu and the face, through RenderPipBoy (see
     * PipBoyScreenCallSite), with the same camera. Its arguments are the
     * menu's screen geometry (FORenderedMenu::GetScreenGeometry, __thiscall
     * on the menu without arguments) and the renderer held at Renderer.
     */
    constexpr uintptr_t GetScreenGeometry          = 0x007FA950;
    constexpr uintptr_t Renderer                   = 0x011F4748;

    /**
     * NiDX9Renderer::m_fZClear, the value the game clears depth to
     * (NiDX9Renderer::SetDepthClear 0x00E75820, set to 1.0 by InitToDefault
     * at 0x00E6B9B3). LOD Flicker Fix patches that load to 0.0, reverses
     * the projections and swaps the depth tests, so it tells which way
     * depth goes.
     */
    constexpr uintptr_t RendererDepthClear         = 0x5E4;

    constexpr uint32_t  LockPickMenuId    = 0x3F6;

    /**
     * CompanionWheelMenu, the companion's orders. Its id is the class that
     * CompanionWheelMenu::Create (0x00754DE0) checks the menu against
     * (return_1075, 0x00755260).
     */
    constexpr uint32_t  CompanionWheelMenuId = 0x433;

    /**
     * The mini-games' scenes shown in the eye images, see
     * findings/minigames.md: each menu's instance, its camera (NiCamera*,
     * from the model of the casino tables) and the state field of each.
     */
    constexpr uintptr_t LockPickInstance     = 0x011DA204;
    constexpr uintptr_t LockPickCamera       = 0x011DA224;
    constexpr uintptr_t SlotMachineInstance  = 0x011DA9A4;
    constexpr uintptr_t SlotMachineCamera    = 0x011DA9D0;
    constexpr uintptr_t SlotMachineSceneRoot = 0x011DA9FC;
    constexpr uintptr_t BlackJackInstance    = 0x011D9050;
    constexpr uintptr_t BlackJackCamera      = 0x011D90BC;
    constexpr uintptr_t RouletteInstance     = 0x011DA878;
    constexpr uintptr_t RouletteCamera       = 0x011DA8D0;
    constexpr uintptr_t CaravanCamera        = 0x011D91A8;

    /**
     * CaravanMenu::pMe and its challenger (Actor*, null when the script runs
     * on an object that is not a character), set by CaravanMenu::Create
     * 0x00741060 from the reference ShowCaravanMenu runs on
     * (findings/caravan.md §1.1).
     */
    constexpr uintptr_t CaravanInstance      = 0x011D917C;
    constexpr uintptr_t CaravanChallenger    = 0x100;

    /**
     * What the lasers read and write in CaravanMenu (findings/caravan.md
     * §1.1, §3.3), checked in CaravanMenu::DoIdle 0x00741500,
     * HandleTrackSelection 0x0074F360, SelectDeckCard 0x0074E480 and
     * SelectTrackCard 0x0074E6D0. eActiveMenu 2 is the game, eGameState 0
     * the only state that takes input. The hand cards are the nodes
     * "Player-Deck_0{i+1}:{i}" of the player's hand model, the slots the
     * nodes "Select{row+1}_01:0" of each track's grid (tracks 0-2 the
     * player's, 3-5 the opponent's, 7 rows each). kCardTracks holds a
     * BSSimpleArray (0x10 bytes) per track and row: the cards on that row.
     * The pending key is read and cleared by DoIdle in state 0, game menu,
     * as one stick step, once fTimeDelta (a global) is more than
     * CaravanStepDelay past fSelectionDelay.
     */
    /**
     * CaravanMenu::pTableGeometry (+0x184), NV_Caravan-Table.NIF: its shape
     * "Table:0" is the wooden planks under the cloth (texture
     * NV_Caravan-Table01.dds, x -28 to 28.9, y -21 to 14.7, z 0 to 1.1),
     * the rest the bet area's sign, the deck's tray and the camera.
     */
    constexpr uintptr_t CaravanTableModel    = 0x184;
    constexpr char      CaravanPlanksShape[] = "Table:0";
    /**
     * CaravanMenu::kCoinObjects (+0x134), a BSSimpleArray of the bet's coins
     * (clones of Currency-Coin_{1-3}.NIF, children of the scene's root),
     * filled by AddCurrencyCoinNif 0x0074FC00. UpdateBettingUI 0x0074A9C0
     * sets each new coin's translation to the centre of a Coin-Placement_NN
     * shape of Currency-Coin_Grid.NIF (z 2.5 to 3.35); the coin's own
     * sequence then drops it from 10.94 to 0.95 above that point.
     */
    constexpr uintptr_t CaravanCoinObjects   = 0x134;

    constexpr uintptr_t CaravanActiveMenu    = 0x28;
    constexpr uintptr_t CaravanGameState     = 0x2C;
    // eGameState 0x16, the game is over (its result shown), and 0x17, the
    // menu closes (findings/caravan.md §1)
    constexpr uint32_t  CaravanStateOver     = 0x16;
    constexpr uint32_t  CaravanStateClosing  = 0x17;
    constexpr uintptr_t CaravanPlayerHandModel = 0x190;
    /**
     * CaravanMenu::pHandGeometries[1] (Opponent_Deck.NIF) and kNPCHand, the
     * opponent's hand, read at 0x0074D7C7 and 0x0074D788 in
     * UpdateGameHandTextures 0x0074D730. The cards in hand are the subtrees
     * "Opponent-Deck_0{i+1}" below the hand's size; their shapes
     * "Opponent-Deck_0{i+1}:{i}" get the card back's texture on +Z.
     */
    constexpr uintptr_t CaravanOpponentHandModel = 0x194;
    constexpr uintptr_t CaravanOpponentHand      = 0xB34;
    constexpr uintptr_t CaravanCardTracks    = 0xB44;
    constexpr uintptr_t CaravanPlayerHand    = 0xB24;
    constexpr uintptr_t CaravanSelectedCard  = 0xE2C;
    constexpr uintptr_t CaravanSelectedTrack = 0xE30;
    constexpr uintptr_t CaravanSelectedRow   = 0xE34;
    constexpr uintptr_t CaravanSelectionDelay = 0xE3C;
    constexpr uintptr_t CaravanTrackGrids    = 0xE54;
    /**
     * CaravanMenu::pCursors[2] (+0xE6C): Select_Add.NIF (a green card where
     * the taken card will go) and Select_Remove.NIF (red, not allowed),
     * children of CaravanSceneRoot. SelectTrackCard (0x0074E6D0) sets the
     * shown one's translation to the world bound centre of the grid's
     * "Select{row+1}_0{column+1}:0", column the cards on the row (at most
     * 3), counted from the left on the opponent's rows too, which fill from
     * the right; the other goes to (0, 0, -50), both to -100 in
     * DeselectTrackCard (0x0074EDD0).
     */
    constexpr uintptr_t CaravanCursors       = 0xE6C;
    constexpr uint32_t  CaravanCursorCount   = 2;
    constexpr uintptr_t CaravanFlags         = 0xE74;
    constexpr uintptr_t CaravanPendingKey    = 0xE80;
    constexpr uintptr_t CaravanTimeDelta     = 0x011D9208;
    constexpr float     CaravanStepDelay     = 0.25f;
    constexpr uint32_t  CaravanGameMenu      = 2;
    constexpr uint32_t  CaravanResultsMenu   = 3;
    constexpr uint32_t  CaravanTrackCount    = 6;
    constexpr uint32_t  CaravanRowCount      = 7;
    constexpr uint32_t  CaravanHandSize      = 8;
    constexpr uintptr_t CaravanCardListSize  = 0x10;
    /**
     * CaravanMenu::pTrackGeometries[6][7] (+0x198), one row model per track
     * and row (Player_{t}_0{r}.NIF, Opponent_{t}_0{r}.NIF), each holding
     * the nodes "Card_0N:{column}", N = column + 1 on the player's rows and
     * 4 - column on the opponent's (UpdateTrackCardTexture 0x0074E220, and
     * "Card{column+1}_In" moves that node). The cards wait at their bind pose until
     * their "Card{column+1}_In" sequence brings them to the row: past the
     * player's edge, or in three piles past the opponent's tracks.
     * iSelectedColumn (+0xE38) is the column a card is being placed in
     * during eGameState 0x0B to 0x0E (DoIdle 0x00741500, case 0xD:
     * pTrackAnimations[iSelectedTrack][iSelectedRow][iSelectedColumn][0]).
     * The constructor leaves pTrackGeometries uninitialised: only
     * CaravanMenu::PrepareGameMenu fills it, and sets eActiveMenu to 2
     * afterwards (0x00740683), so it is read only in the game menu.
     */
    constexpr uintptr_t CaravanTrackModels   = 0x198;
    constexpr uintptr_t CaravanSelectedColumn = 0xE38;
    constexpr uint32_t  CaravanRowCards      = 4;
    constexpr uint32_t  CaravanStatePlaceFirst = 0x0B;
    constexpr uint32_t  CaravanStatePlaceLast  = 0x0E;
    /** uiFlags: a hand card is taken, the first three cards, a track discard */
    constexpr uint32_t  CaravanFlagSelectTrack  = 0x1000;
    constexpr uint32_t  CaravanFlagTrackSetup   = 0x800;
    constexpr uint32_t  CaravanFlagDestroyTrack = 0x2000;
    /**
     * uiFlags 0x4000: the AI plays (set by DoIdle's state 0x15). It places
     * its card in state 0x0B (the first three) or 0x0D, as the player's,
     * from iSelectedTrack/Row/Column, which ProcessAI's move filled
     */
    constexpr uint32_t  CaravanFlagOpponent     = 0x4000;
    constexpr uint32_t  CaravanStateStartTrack  = 0x0B;
    constexpr uint32_t  CaravanStateAddToTrack  = 0x0D;
    /** Pending keys, as DoKey writes them */
    constexpr uint32_t  CaravanKeyLeft       = 0x80000001;
    constexpr uint32_t  CaravanKeyRight      = 0x80000002;
    constexpr uint32_t  CaravanKeyUp         = 0x80000003;
    /**
     * The values of the tracks (findings/caravan.md §3.4): kTrackInfos holds
     * 12 bytes per track, the value at +8 (CaravanMenu::UpdateTrackValue
     * 0x0074EE70). The game's tiles of the values are in the rectangles
     * CGM_PlayerTrackRect and CGM_NPCTrackRect of the tile set pTiles[2]
     * (caravan_game_menu.xml): their visible is a constant the game sets
     * once, at the move to the game, and the values copy it. They are found
     * with Tile::GetTileByName (__cdecl, tile, name).
     */
    constexpr uintptr_t CaravanTrackInfos    = 0xDE4;
    constexpr uintptr_t CaravanTrackInfoSize = 12;
    constexpr uintptr_t CaravanTrackValue    = 8;
    constexpr uintptr_t CaravanGameTiles     = 0x38;
    constexpr char      CaravanPlayerValuesTile[] = "CGM_PlayerTrackRect";
    constexpr char      CaravanOpponentValuesTile[] = "CGM_NPCTrackRect";
    /**
     * The cards left in the draw piles: kPlayerDeck (+0xB04) and kNPCDeck
     * (+0xB14), BSSimpleArrays whose size DoIdle writes to the "_Value" of
     * pTiles[29] and [30] (e.g. at 0x00743CB4-0x00743D19).
     * Those tiles, CGM_PlayerCardNum and CGM_NPCCardNum, are children of
     * CGM_CardNumRect (caravan_game_menu.xml), whose visible copies its
     * parent's.
     */
    constexpr uintptr_t CaravanPlayerPile    = 0xB04;
    constexpr uintptr_t CaravanOpponentPile  = 0xB14;
    constexpr char      CaravanPilesTile[]   = "CGM_CardNumRect";
    constexpr uintptr_t TileGetByName        = 0x00A08B20;
    constexpr uint8_t   TileGetByNamePrologue[] = { 0x55, 0x8B, 0xEC, 0x81, 0xEC, 0x88, 0x08, 0x00, 0x00 };

    /**
     * Caravan's deck building (eActiveMenu 1), checked in CaravanMenu::DoIdle
     * 0x00741500, DoGamepad 0x00747D30 and SwapDeckBuildingTextures
     * 0x0074B700. The deck meter is pTiles[15] (+0x6C); its value (the trait
     * in the global CaravanMenu::iUT_CurrentValue) is the collection's card
     * in the middle. Slot i (0-23) of both rows shows the card at that value
     * minus 11 + i: shapes "Deck_{i+1:02}:{i}" of pActiveDeckGeometry (the
     * deck's row) and "Available_{i+1:02}:{i}" of pInactiveDeckGeometry,
     * NV_Caravan-Deck.NIF and -Available.NIF. With a gamepad DoIdle moves the
     * value one card per animation (states 5 and 6) while the left stick is
     * off its dead zone; A adds kDeck[value] to the deck and X takes it out,
     * the byte +0x98 of the kDeck entry saying whether it is in.
     */
    constexpr uint32_t  CaravanDeckBuildingMenu  = 1;
    constexpr uintptr_t CaravanDeckMeterTile     = 0x6C;
    constexpr uintptr_t CaravanCurrentValueTrait = 0x011D9170;
    constexpr uintptr_t CaravanAvailableModel    = 0x188;
    constexpr uintptr_t CaravanDeckModel         = 0x18C;
    constexpr uintptr_t CaravanCollection        = 0xA6C;
    constexpr uintptr_t CaravanCollectionSize    = 0xAF0;
    constexpr uintptr_t CaravanCardInDeck        = 0x98;
    /**
     * The game menu's prompts "discard card" and "discard caravan",
     * pTiles[20] and [21] (CGM_DiscardCardButton, CGM_DiscardTrackButton of
     * caravan_game_menu.xml): their "_xbox_button" is the LT and RT image,
     * set once by the menu file.
     */
    constexpr uintptr_t CaravanDiscardCardPrompt  = 0x80;
    constexpr uintptr_t CaravanDiscardTrackPrompt = 0x84;

    constexpr uint32_t  SlotMachineMenuId    = 0x438;
    constexpr uint32_t  BlackJackMenuId      = 0x439;
    constexpr uint32_t  RouletteMenuId       = 0x43A;
    constexpr uint32_t  CaravanMenuId        = 0x43B;

    /** Every one of these menus keeps its stage at this offset */
    constexpr uintptr_t MinigameState        = 0x28;
    constexpr uint32_t  LockStateTurning     = 3;
    constexpr uint32_t  LockStateTension     = 4;
    constexpr uint32_t  SlotMachineStateBet  = 6;
    constexpr uint32_t  SlotMachineStatePayoutIn  = 4;
    constexpr uint32_t  SlotMachineStatePayoutOut = 5;
    constexpr char      SlotMachinePayoutScreen[] = "Payout_Screen";
    /** The lever's node: it turns about its own X axis, its translation is
     *  the pivot (NV_SlotMachine-Minigame*.nif, findings/minigames.md §13) */
    constexpr char      SlotMachineLever[]        = "Slot-Machine_Arm";
    constexpr uint32_t  BlackJackStateTurn   = 4;
    constexpr uint32_t  RouletteStateBet     = 4;

    /**
     * The calls to NiRenderer::ClearBuffer (RendererClearBuffer) that clear
     * the depth buffer at the start of the scenes that can lie on an object
     * of the world: BlackJackMenu, SlotMachineMenu, RouletteMenu and
     * CaravanMenu::DrawScene (0x00740F30 for Caravan's).
     */
    constexpr uintptr_t BlackJackDepthClearSite   = 0x00733530;
    constexpr uintptr_t SlotMachineDepthClearSite = 0x007C19F0;
    constexpr uintptr_t RouletteDepthClearSite    = 0x007BBD20;
    constexpr uintptr_t CaravanDepthClearSite     = 0x00740F60;

    /**
     * The vigor tester of character creation (LoveTesterMenu, findings/
     * minigames.md §10). Its scene, Draw3DElements 0x007948D0, holds the
     * world's machine itself: the Activate and Cabinet models (BSFadeNode*
     * fields of the instance at 0x5C and LoveTesterCabinetModel, children of
     * the menu's shadow scene node, so that their world transform is their
     * place in the scene), in the frame of the model of the world's
     * VCG01VigorTester activator. Mouse clicks go to
     * the full-screen hot rectangle, then the menu picks its buttons with
     * NiCamera::WindowPointToRay of its camera at the cursor.
     * LoveTesterDepthClearSite is its call to RendererClearBuffer.
     */
    constexpr uint32_t  LoveTesterMenuId          = 0x432;
    constexpr uintptr_t LoveTesterInstance        = 0x011DA2C8;
    constexpr uintptr_t LoveTesterCamera          = 0x011DA2F4;
    constexpr uintptr_t LoveTesterCabinetModel    = 0x60;

    /**
     * The buttons the menu's click picks (HandleClick, case 5): those of the
     * current page, LoveTesterPages + LoveTesterPageSize * the page at
     * LoveTesterPage (pages up to LoveTesterLastPage), then those of the whole
     * machine, LoveTesterCommonButtons. Each is a BSSimpleArray (base
     * pointer at +4, size at +8) of buttons whose node (NiAVObject*) is at
     * LoveTesterButtonNode; the pick is on that node's geometry.
     */
    constexpr uintptr_t LoveTesterPage            = 0x48;
    constexpr uint32_t  LoveTesterLastPage        = 8;
    constexpr uintptr_t LoveTesterPages           = 0x84;
    constexpr uintptr_t LoveTesterPageSize        = 0x20;
    constexpr uintptr_t LoveTesterCommonButtons   = 0x1A4;
    constexpr uintptr_t SimpleArrayBase           = 0x4;
    constexpr uintptr_t SimpleArraySize           = 0x8;
    constexpr uintptr_t LoveTesterButtonNode      = 0x8;
    constexpr uintptr_t LoveTesterDepthClearSite  = 0x0079491C;

    /**
     * ShadowSceneNode::kLightingOffset, on the world's shadow scene node
     * (ShadowSceneNodes[0]). The shaders add it to the position of every
     * point light and to the eye, whatever scene they draw.
     * DrawWorld_Setup1stPerson sets it to minus the player's position for
     * the first-person pass, so that nothing else lit by a point light can
     * be drawn with it: see findings/minigames.md §5.
     */
    constexpr uintptr_t ShadowSceneLightingOffset = 0x1E4;

    /**
     * TESObjectACTI: its form type and the path of its model
     * (TESModelTextureSwap at +0x3C, then TESModel::strModel, whose
     * BSStringT starts with the characters' pointer).
     */
    constexpr uint8_t   FormTypeActivator    = 0x15;
    constexpr uintptr_t ActivatorModelPath   = 0x40;

    /**
     * TESObjectREFR::Get3D, not the player's override: __thiscall without
     * arguments, it gives the third-person model of the player
     * (PlayerCharacter::Get3D(false), 0x00950BB0, calls it). Checked against
     * its first bytes.
     */
    constexpr uintptr_t RefGet3D             = 0x0043FCD0;
    constexpr uint8_t   RefGet3DPrologue[]   = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x89, 0x4D, 0xFC, 0xA1 };

    /// A character's body, where the skeleton has one
    constexpr char      PelvisNodeName[]     = "Bip01 Pelvis";

    /**
     * LockPickMenu: the pin's slider (tile, with the trait id held at
     * LockPickSliderTrait for its position) and the tile whose width is its
     * range.
     */
    constexpr uintptr_t LockPickSlider       = 0x68;
    constexpr uintptr_t LockPickSliderRange  = 0x64;
    constexpr uintptr_t LockPickSliderTrait  = 0x011DA1FC;

    /**
     * RouletteMenu: the bet selector's position on the felt, written by the
     * menu while a stick or the mouse moves, within the limits of the
     * RouletteSelector constants.
     */
    constexpr uintptr_t RouletteSelectorX    = 0x3FD4;
    constexpr uintptr_t RouletteSelectorY    = 0x3FD8;
    constexpr float     RouletteSelectorMinX = -27.5f;
    constexpr float     RouletteSelectorMaxX = 28.0f;
    constexpr float     RouletteSelectorMinY = -13.3f;
    constexpr float     RouletteSelectorMaxY = 13.1f;

    /** The vtable that tells a world's terminal among the rendered menus */
    constexpr uintptr_t TerminalVtable       = 0x0106EBE4;
    /**
     * FORenderedMenuRaceSex, the rendered menu of RaceSexMenu (0x40C): the
     * Reflectron of the character creation, the barber's and the surgeon's
     * projectors. Same FORenderedMenu layout as the terminal (screen, model,
     * camera, initialised flag); its Draw renders the face into a texture of
     * its own and then the tiles into the given texture, and its Pick casts
     * the menu camera's ray through the cursor at the projector's buttons.
     * See findings/menu-scenes.md.
     */
    constexpr uintptr_t RaceSexRenderedVtable = 0x010759EC;
    constexpr uint32_t  RaceSexMenuId         = 0x40C;
    constexpr uintptr_t LockPickSceneRoot = 0x011DA24C;
    constexpr char      LockPickBackdrop[] = "shadow";

    /**
     * NiObjectNET name (const char*), NiNode children (NiTArray: entries,
     * then the used size, which may include null entries) and the
     * GetAsNiNode vtable slot (returns this for nodes, null for geometry).
     */
    constexpr uintptr_t ObjectName          = 0x08;
    constexpr uintptr_t ObjectGetAsNodeSlot = 0x0C;
    constexpr uintptr_t NodeChildren        = 0xA0;
    constexpr uintptr_t NodeChildCount      = 0xA6;

    /**
     * Display settings (Setting objects, the value is at +4), see
     * findings/resolution.md. The renderer setup copies iSize W and iSize H
     * into its own globals once, at the checked site, long after the first
     * Direct3DCreate9 (the launcher check). bFull Screen is read at run time
     * through GetIsFullscreen, which is checked too.
     */
    constexpr uintptr_t SettingValue          = 0x4;
    constexpr uintptr_t SettingSizeWidth      = 0x011C73DC;
    constexpr uintptr_t SettingSizeHeight     = 0x011C718C;
    constexpr uintptr_t SettingFullScreen     = 0x011C77B4;
    /** Name of a setting, "name:section": a pointer in the Setting object */
    constexpr uintptr_t SettingName           = 0x8;

    /**
     * Text of the game's messages, see findings/tutorials.md.
     *
     * TESDescription::GetDescription (__thiscall, form or null, chunk) is
     * reached through a virtual table; MessageDescriptionSlot is the entry of
     * BGSMessage's, which changes messages only and not books or perks.
     * MessageDescription is the TESDescription's place in a BGSMessage.
     *
     * ControlPushText (GetControlPushTextFor, __cdecl, action, buffer, with
     * the prefix) gives the name of a control in a text's &sUActn...; tag, and
     * has a single caller. Its prefixes are string settings ("press", and
     * "pull" for a trigger), action ControlActionAttack being the trigger's.
     * SettingLanguage is the string setting sLanguage:General.
     */
    constexpr uintptr_t DescriptionGetText          = 0x00482E90;
    constexpr uintptr_t MessageDescriptionSlot      = 0x010337A4;
    constexpr uintptr_t MessageDescription          = 0x24;
    constexpr uintptr_t ControlPushText             = 0x007039B0;
    constexpr uintptr_t ControlTextCallSite         = 0x00707118;
    constexpr uint32_t  ControlActionAttack         = 4;
    constexpr uintptr_t SettingControlTextPrefix    = 0x011D3FC4;
    constexpr uintptr_t SettingControlTriggerPrefix = 0x011D4A08;
    constexpr uintptr_t SettingLanguage             = 0x011C3CB4;

    /**
     * Settings the VR layer replaces on the first D3D9 interface, see
     * findings/game-settings.md. WinMain has read the INI files by then; the
     * audio setup (TESMain::TESMain), TESRenderer::Init and the run-time
     * readers come after it.
     */
    constexpr uintptr_t SettingForceHighDetailReflections = 0x011C7C00;
    constexpr uintptr_t SettingMultiThreadAudio           = 0x011F6DFC;
    constexpr uintptr_t SettingUseAudioDebugInformation   = 0x011F6E5C;
    constexpr uintptr_t SettingAudioCacheSize             = 0x011F6EC8;
    constexpr uintptr_t SettingMaxSizeForCachedSound      = 0x011F6ED4;
    constexpr uintptr_t SettingSelectivePurgeOnFastTravel = 0x011C3C10;
    constexpr uintptr_t SettingBackgroundLoadLipFiles     = 0x011E05EC;
    constexpr uintptr_t SettingPreemptivelyUnloadCells    = 0x011C3D40;
    constexpr uintptr_t Setting30GrassVS                  = 0x011C7308;
    constexpr uintptr_t SettingDoHighDynamicRange         = 0x011C76C0;
    constexpr uintptr_t SettingUseBlurShader              = 0x011C7768;
    constexpr uintptr_t SettingLightEffectFadeDuration    = 0x011DB2BC;
    /// Display settings named by JIP LN and JohnnyGuitar NVSE (same addresses)
    constexpr uintptr_t SettingShadowFadeStart            = 0x011C7568;
    constexpr uintptr_t SettingShadowFadeRange            = 0x011C7400;
    constexpr uintptr_t SettingDrawShadows                = 0x011C74D4;
    constexpr uintptr_t SettingActorShadowCountInt        = 0x011C72D8;
    constexpr uintptr_t SettingActorShadowCountExt        = 0x011C72E4;
    /// bAlwaysActive:General, TESMain::SetActive (0x00871C90) keeps the game
    /// running when its window is deactivated
    constexpr uintptr_t SettingAlwaysActive               = 0x011DEED8;

    constexpr uintptr_t RendererSizeReadSite  = 0x004DA730;
    constexpr uint8_t   RendererSizeRead[] = {
      0xB9, 0xDC, 0x73, 0x1C, 0x01, 0xE8, 0xB6, 0x5C, 0xF7, 0xFF, 0xA3, 0x7C, 0x94, 0x18, 0x01,
      0xB9, 0x8C, 0x71, 0x1C, 0x01, 0xE8, 0xA7, 0x5C, 0xF7, 0xFF, 0xA3, 0x80, 0x94, 0x18, 0x01,
    };
    constexpr uintptr_t GetIsFullscreen = 0x00446E10;
    constexpr uint8_t   GetIsFullscreenPrologue[] = { 0x55, 0x8B, 0xEC, 0xB9, 0xB4, 0x77, 0x1C, 0x01 };

    /**
     * The idle camera, see findings/camera.md §7. PlayerCharacter::Update
     * counts the time without input and turns the third-person camera
     * around the player past fVanityModeAutoDelay, unless the
     * bDisableAutoVanityMode:General setting (bool value at SettingValue)
     * is set. The checked site is where it reads the setting, the call is
     * SettingT::operator! (lStewieAl's Tweaks replaces it, and reads the same
     * setting first).
     */
    constexpr uintptr_t DisableAutoVanitySetting = 0x011E09E0;
    constexpr uintptr_t AutoVanityCheckSite      = 0x0094358E;
    constexpr uint8_t   AutoVanityCheck[] = { 0xB9, 0xE0, 0x09, 0x1E, 0x01 };
    constexpr uintptr_t AutoVanityCallSite       = 0x00943593;
    constexpr uintptr_t SettingIsOff             = 0x004B9930;

    /**
     * The kill camera, see findings/camera.md §7. The player's mode
     * (KILL_CAM_TYPE: 0 none, 1 player, 2 cinematic) is at
     * PlayerKillCamMode, copied from iKillCamera:GamePlay by the player's
     * constructor at the checked site. PlayerCharacter::SetKillCamModeCallback
     * (__thiscall, mode) sets it and ends a kill camera of the old mode
     * that is running.
     */
    constexpr uintptr_t PlayerKillCamMode      = 0x7C0;
    constexpr int32_t   KillCamPlayer          = 1;
    constexpr int32_t   KillCamCinematic       = 2;
    constexpr uintptr_t KillCamModeStoreSite   = 0x00938F73;
    constexpr uint8_t   KillCamModeStore[] = {
      0xB9, 0x7C, 0x08, 0x1E, 0x01, 0xE8, 0x53, 0x45, 0xB0, 0xFF,
      0x8B, 0x8D, 0x54, 0xFF, 0xFF, 0xFF, 0x8B, 0x10, 0x89, 0x91, 0xC0, 0x07, 0x00, 0x00,
    };
    constexpr uintptr_t SetKillCamModeCallback = 0x007D12D0;
    constexpr uint8_t   SetKillCamModeCallbackPrologue[] = {
      0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D, 0xF8, 0x8B, 0x4D, 0xF8, 0xE8, 0x5F, 0x00, 0x00, 0x00,
    };

    /**
     * The view the player asks for, see findings/camera.md §3 and §8. The
     * player's bWant3rdPerson byte is set by the POV control and kept in
     * saves; PlayerCharacter::SetFirstPerson (__thiscall, bool first)
     * clears it, and the camera update then goes back to first person.
     */
    constexpr uintptr_t PlayerWantsThirdPerson = 0x64C;
    constexpr uintptr_t SetFirstPerson         = 0x00950110;
    constexpr uint8_t   SetFirstPersonPrologue[] = {
      0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D, 0xF8, 0x8B, 0x45, 0xF8,
      0x0F, 0xB6, 0x88, 0x4C, 0x06, 0x00, 0x00,
    };

    /**
     * The game's temporary third person, see findings/camera.md §8.1:
     * PlayerCharacter::ForceTemp3rdPerson sets the player's bTemp3rdPerson
     * byte to use furniture (TESFurniture::Activate, sitting down and
     * getting up) and for the Sandman and Cannibal kills;
     * PlayerCharacter::UpdateTemp3rdPerson (0x009503D0) clears it and goes
     * back to first person once the animation is over. Its read there,
     * movzx ecx, byte [eax+0x64D], checks the offset.
     */
    constexpr uintptr_t PlayerTempThirdPerson     = 0x64D;

    /**
     * PlayerCharacter::GetCannibal (__thiscall, bool, vtable slot read by
     * the GetIsInCannibalAction console command): the player is under AI
     * control and its process's current package (BaseProcess vtable +0x22C)
     * is of type 38, PACKAGE_TYPE_CANNIBAL (TESPackage::GetPackType, movsx
     * [+0x20]). PlayerCharacter::InitiateCannibalPackage (0x009694D0) sets
     * that control and the temporary third person; HighProcess::
     * ProcessCannibal (0x00904DA0) clears the control once the idle is done.
     * GOG database, findings/camera.md §8.8.
     */
    constexpr uintptr_t PlayerGetCannibal         = 0x00969760;
    constexpr uint8_t   PlayerGetCannibalPrologue[] = {
      0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x89, 0x4D, 0xF8, 0x8B, 0x4D, 0xF8,
    };

    /**
     * PlayerCharacter::Show1stPerson (__thiscall, bool first), which culls
     * one of the player's two roots and shows the other, and stores which
     * one is shown in bActually3rdPerson (PlayerThirdPerson, +0x64B). It
     * refuses the first person while bTemp3rdPerson is set, and the camera
     * update (UpdateFirstPersonZoom 0x00950290) calls it only once, when
     * b3rdPerson goes back to 0: see findings/camera.md §8.7. The vanity
     * camera flag (PlayerCharacter::bIsVanityMode) holds that call back too.
     */
    constexpr uintptr_t Show1stPerson         = 0x00951A10;
    constexpr uint8_t   Show1stPersonPrologue[] = {
      0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x0B, 0x82, 0xF1, 0x00,
      0x64, 0xA1, 0x00, 0x00, 0x00, 0x00, 0x50, 0x81, 0xEC, 0xB8, 0x00, 0x00, 0x00,
    };
    constexpr uintptr_t VanityModeActive      = 0x011E07B8;

    /**
     * PlayerCharacter::p1stPersonAnimation, the first-person skeleton's
     * animation data, which PlayerCharacter::GetAnimation (0x00950A10, the
     * Actor vtable slot +0x1E4) gives in first person: scripts play their
     * idles on it then (Script::PlayIdle 0x005CB2D0 and Cmd_IsIdlePlaying
     * test that animation), such as waking up and getting out of bed at a
     * new game, and the camera follows its camera node. Its read there,
     * cmp dword [ecx+0x690], 0, checks the offset.
     *
     * Animation::SpecialIdlePlaying (__thiscall, bool: the idle at +0x124,
     * an AnimIdle, is in its playing state, 2, its state at +0x8). See
     * findings/camera.md §8.6.
     */
    constexpr uintptr_t PlayerFirstPersonAnimation = 0x690;
    constexpr uintptr_t PlayerGetAnimationReadSite = 0x00950A3F;
    constexpr uint8_t   PlayerGetAnimationRead[]   = { 0x83, 0xB9, 0x90, 0x06, 0x00, 0x00, 0x00 };
    constexpr uintptr_t AnimationSpecialIdlePlaying = 0x004985B0;
    constexpr uint8_t   AnimationSpecialIdlePlayingPrologue[] = {
      0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x4D, 0xFC, 0x81, 0xC1, 0x24, 0x01, 0x00, 0x00 };
    constexpr uintptr_t AnimationIdle             = 0x124;
    constexpr uintptr_t AnimIdleState             = 0x8;
    constexpr uintptr_t TempThirdPersonReadSite   = 0x009503DA;
    constexpr uint8_t   TempThirdPersonRead[]     = { 0x0F, 0xB6, 0x88, 0x4D, 0x06, 0x00, 0x00 };

    /**
     * BaseProcess::GetKnockedState, a vtable slot (__thiscall, 0 if the
     * actor is not knocked down), read in PlayerCharacter::UpdateTemp3rdPerson:
     * mov eax, [edx+0x40C].
     */
    constexpr uintptr_t ProcessGetKnockedStateSlot = 0x40C;
    constexpr uintptr_t ProcessGetKnockedStateSite = 0x0095040E;
    constexpr uint8_t   ProcessGetKnockedStateRead[] = { 0x8B, 0x82, 0x0C, 0x04, 0x00, 0x00 };

    /** LoadingMenu*, not null while a loading screen is shown */
    constexpr uintptr_t LoadingMenu = 0x011DA0C0;

    /** Main::bInMenuMode, a bool set while any menu (Pip-Boy included) pauses the game */
    constexpr uintptr_t MenuMode = 0x011DEA2B;

    /**
     * Interface::IsInMenuMode (__cdecl), what MenuMode is made from. It stays
     * true while a casino game runs in real time, when MenuMode does not.
     */
    constexpr uintptr_t IsInMenuMode = 0x00702360;
    constexpr uint8_t   IsInMenuModePrologue[] = { 0x55, 0x8B, 0xEC, 0xE8 };

    /**
     * What keeps the world running behind a casino game, findings/minigames.md
     * §9. TESMain::OnIdle reads the menu mode twice. The first read decides
     * on the player's update, and stays. The second decides on everything else
     * (timer, animations, AI threads); LiveMenuModeFrameSite is that one.
     * LiveMenuModeSites: the other tests that hold the world still (shader
     * time, footsteps and jumps, sky sounds, actors' breath, the memory sort).
     * With the AI threads running, the interface's idle runs on them
     * (InterfaceIdleThreadSites); the menu has to stay on the main thread, so
     * it runs before they start, at SetMainRenderingSite (__cdecl, one argument).
     * Sounds: PreIdleStuff counts its pauses (SoundPauses and VoicePauses of
     * InterfaceManager, read through its pointer), and only undoes those
     * counted; BSAudio's four functions are __thiscall on the AudioSingleton.
     */
    constexpr uintptr_t LiveMenuModeFrameSite = 0x0086E79E;
    constexpr uintptr_t LiveMenuModeSites[] = {
      0x0063E0F8, 0x00837D05, 0x008387C5, 0x0086A4A1, 0x0086A4DE, 0x0086EEAF, 0x008898BD };
    constexpr uintptr_t SetMainRendering      = 0x008C80E0;
    constexpr uintptr_t SetMainRenderingSite  = 0x0086EC78;
    constexpr uintptr_t InterfaceIdle         = 0x0086FD70;
    constexpr uintptr_t InterfaceIdleThreadSites[] = { 0x008C7BE9, 0x008C7DB9 };
    constexpr uintptr_t InterfaceLastMinuteUpdate = 0x007058E0;
    constexpr uintptr_t InConsole             = 0x011DEA2E;
    constexpr uintptr_t InterfaceManagerInstance = 0x011D8A80;
    constexpr uintptr_t InterfaceSoundPauses  = 0x20;
    constexpr uintptr_t InterfaceVoicePauses  = 0x21;
    constexpr uintptr_t AudioPauseAnimationSounds   = 0x0070BBA0;
    constexpr uintptr_t AudioUnpauseAnimationSounds = 0x0070BBC0;
    constexpr uintptr_t AudioPauseWorldVoices       = 0x0070BBE0;
    constexpr uintptr_t AudioUnpauseWorldVoices     = 0x0070BC00;
    constexpr uintptr_t PlayerInCombat        = 0xDF0;

    /**
     * What holds the Caravan challenger in place while the world runs behind
     * the game (findings/caravan.md §3.5), as the script command SetRestrained
     * 1 does: Actor::SetRestrained (__thiscall, bool) sets the life state
     * Actor::uiLifeState to Restrained and stops the actor, then
     * Actor::EndMovement (__thiscall) ends their path. A restrained actor
     * cannot move (Actor::CanMove) and gets no idle from its AI
     * (HighProcess::SetupSpecialIdle), only those asked for by name.
     * SetRestrained 0 sets it back to Alive only while it is Restrained.
     */
    constexpr uintptr_t ActorSetRestrained    = 0x008ACE50;
    constexpr uint8_t   ActorSetRestrainedPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x0F, 0xB6, 0x45, 0x08 };
    constexpr uintptr_t ActorEndMovement      = 0x0087FAA0;
    constexpr uint8_t   ActorEndMovementPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x45, 0xFC };
    constexpr uint32_t  ActorLifeAlive        = 0;
    constexpr uint32_t  ActorLifeRestrained   = 5;

    /**
     * What has the Caravan challenger hold up a hand as if it held cards
     * (findings/caravan.md §3.8), as the script command PlayIdle does
     * (Script::PlayIdle 0x005CB2D0): the actor's virtual GetAnimation
     * (__thiscall, the Animation or null), then, once
     * AnimationSpecialIdlePlaying is false and Animation::spAnimIdleQueued
     * is null, the process's virtual SetCurrentProcessIdle (__thiscall, the
     * TESIdleForm) and AddPostAnimationAction (__thiscall,
     * POSTANIM_ACTION_PICK_IDLE_CALL). Read from the instructions at
     * 0x005CB3A0, 0x005CB3E4, 0x005CB4DB and 0x005CB504. Both process slots
     * are empty but in HighProcess (0x008D9410, 0x00903180), the process of
     * a character close to the player. The idle is LooseReadPaperOnHandA
     * (FalloutNV.esm, a sheet read in a raised left hand, no conditions,
     * loop of 1.7 s played 5 times), form type TESIdleForm.
     */
    constexpr uintptr_t ActorGetAnimationSlot       = 0x1E4;
    constexpr uintptr_t AnimationIdleQueued         = 0x128;
    constexpr uintptr_t ProcessSetCurrentIdleSlot   = 0x71C;
    constexpr uintptr_t ProcessAddPostAnimationSlot = 0x614;
    constexpr uint32_t  PostAnimationPickIdle       = 0x80;
    constexpr uint32_t  CaravanHoldCardsIdle        = 0x0005DB21;
    constexpr uint8_t   FormTypeIdle                = 0x48;

    /**
     * Keeping that idle up, then ending it. Animation::uiLoopCounts (+0x7C,
     * an int per animation section) counts the loops a section has left:
     * Animation::Update (0x00491180) decrements it at each loop unless it
     * is -1, which loops for ever (the counter JohnnyGuitar's StopIdleLoop
     * zeroes). The AnimIdle at Animation::spAnimIdle holds its section at
     * +0x14, its two add-on objects (the TESObjectANIO models the idle
     * brings, here the sheet aoExamPaperA 0x5DB23, attached by the game to
     * the bone its NIF names) at +0x24 and its TESIdleForm at +0x2C. The
     * process's virtual FreeUpSpecialIdle (__thiscall, the actor; slot
     * 0xD8, HighProcess 0x008DAF20, empty in the other processes) ends the
     * idle through Animation::SpecialIdleFree (0x00498910), as JIP LN's
     * StopIdle does.
     */
    constexpr uintptr_t AnimationLoopCounts         = 0x7C;
    constexpr int32_t   AnimationLoopForever        = -1;
    constexpr uint32_t  AnimationSections           = 8;
    constexpr uintptr_t AnimIdleSection             = 0x14;
    constexpr uintptr_t AnimIdleAddOns              = 0x24;
    constexpr uint32_t  AnimIdleAddOnCount          = 2;
    constexpr uintptr_t AnimIdleForm                = 0x2C;
    constexpr uintptr_t ProcessFreeSpecialIdleSlot  = 0xD8;

    /**
     * What has the held Caravan challenger look at the player, as a
     * script's head tracking would: the process's virtual
     * SetScriptHeadTrackTarget (__thiscall, the reference; slot 0x62C,
     * HighProcess 0x00900F50) and ClearScriptHeadTrackTarget (__thiscall,
     * bool: false gives the head back to the other targets at once; slot
     * 0x648, HighProcess 0x00901190), both empty in the other processes.
     * Actor::ProcessTracking then aims the head at the target's
     * GetLookingAtLocation (findings/npc-gaze.md).
     */
    constexpr uintptr_t ProcessSetScriptHeadTrackSlot   = 0x62C;
    constexpr uintptr_t ProcessClearScriptHeadTrackSlot = 0x648;

    /**
     * HUDMainMenu*, the HUD. Its top-level element groups are Tile* fields,
     * see findings/hud.md. HUDMainMenu::Create reads the pointer before it
     * stores each group, which is checked at these sites
     * (mov ecx,[HudMainMenu] / mov [ecx+offset],eax).
     */
    constexpr uintptr_t HudMainMenu = 0x011D96C0;
    constexpr uintptr_t HudMessagesStoreSite      = 0x0076D4E8;
    constexpr uintptr_t HudQuestReminderStoreSite = 0x0076CF81;
    constexpr uintptr_t HudSubtitlesStoreSite     = 0x0076DF31;
    constexpr uint8_t   HudMessagesStore[]      = { 0x8B, 0x0D, 0xC0, 0x96, 0x1D, 0x01, 0x89, 0x81, 0x34, 0x01, 0x00, 0x00 };
    constexpr uint8_t   HudQuestReminderStore[] = { 0x8B, 0x0D, 0xC0, 0x96, 0x1D, 0x01, 0x89, 0x81, 0x24, 0x01, 0x00, 0x00 };
    constexpr uint8_t   HudSubtitlesStore[]     = { 0x8B, 0x0D, 0xC0, 0x96, 0x1D, 0x01, 0x89, 0x81, 0x3C, 0x01, 0x00, 0x00 };
    constexpr uintptr_t HudHitPointsStoreSite     = 0x0076C7AE;
    constexpr uintptr_t HudInfoStoreSite          = 0x0076D6BF;
    constexpr uintptr_t HudActionPointsStoreSite  = 0x0076C185;
    constexpr uint8_t   HudHitPointsStore[]     = { 0x8B, 0x0D, 0xC0, 0x96, 0x1D, 0x01, 0x89, 0x81, 0x18, 0x01, 0x00, 0x00 };
    constexpr uint8_t   HudInfoStore[]          = { 0x8B, 0x0D, 0xC0, 0x96, 0x1D, 0x01, 0x89, 0x81, 0x38, 0x01, 0x00, 0x00 };
    constexpr uint8_t   HudActionPointsStore[]  = { 0x8B, 0x0D, 0xC0, 0x96, 0x1D, 0x01, 0x89, 0x81, 0x14, 0x01, 0x00, 0x00 };

    /**
     * Tile of every menu, indexed by menu id minus FirstMenuId: an array of
     * Tile* and its uint16 count. GetMenuTile (0x00A09030) reads both, which
     * is checked at the given site (movzx ecx,[count] / cmp / jbe / mov edx,[tiles]).
     * The HUD is menu HudMenuId.
     */
    constexpr uintptr_t MenuTiles       = 0x011F350C;
    constexpr uintptr_t MenuTileCount   = 0x011F3512;
    constexpr uint32_t  FirstMenuId     = 0x3E9;
    constexpr uint32_t  HudMenuId       = 0x3EC;
    constexpr uintptr_t MenuTileReadSite = 0x00A0904E;
    constexpr uint8_t   MenuTileRead[]  = { 0x0F, 0xB7, 0x0D, 0x12, 0x35, 0x1F, 0x01, 0x3B, 0xC8,
                                            0x76, 0x15, 0x8B, 0x15, 0x0C, 0x35, 0x1F, 0x01 };

    /**
     * InterfaceManager*, read by InterfaceManager::GetSingleton, which is
     * checked against its bytes (push ebp / mov ebp,esp / mov eax,[pointer] / pop ebp / ret)
     */
    constexpr uintptr_t InterfaceManager = 0x011D8A80;
    constexpr uintptr_t InterfaceManagerGetSingleton = 0x004B7210;
    constexpr uint8_t   InterfaceManagerGetSingletonBytes[] = { 0x55, 0x8B, 0xEC, 0xA1, 0x80, 0x8A, 0x1D, 0x01, 0x5D, 0xC3 };

    /** HUDMainMenu fields holding the HUD groups shown in front of the head */
    constexpr uintptr_t HudQuestReminder = 0x124;
    constexpr uintptr_t HudMessages      = 0x134;
    constexpr uintptr_t HudSubtitles     = 0x13C;
    constexpr uintptr_t HudXpMeter       = 0x144;

    /**
     * XPMeter group (XP gained and "LEVEL UP"). HUDMainMenu::Create stores
     * it at the given site and sets its x, y and base height (trait
     * TileTraitXpMeterBaseY) from the screen size; UpdateVisibilityState
     * sets its y from that base, which is checked at the given site
     * (push 0x1007 / mov edx,[HudMainMenu] / mov ecx,[edx+0x144]). See
     * findings/hud.md §11.
     */
    constexpr uintptr_t HudXpMeterStoreSite = 0x0076E2D9;
    constexpr uint8_t   HudXpMeterStore[]   = { 0x8B, 0x0D, 0xC0, 0x96, 0x1D, 0x01, 0x89, 0x81, 0x44, 0x01, 0x00, 0x00 };
    constexpr uintptr_t HudXpMeterBaseReadSite = 0x00771BA3;
    constexpr uint8_t   HudXpMeterBaseRead[]   = { 0x68, 0x07, 0x10, 0x00, 0x00, 0x8B, 0x15, 0xC0, 0x96, 0x1D, 0x01,
                                                   0x8B, 0x8A, 0x44, 0x01, 0x00, 0x00 };
    constexpr uint32_t  TileTraitXpMeterBaseY  = 0x1007;

    /**
     * RadiationMeter group (radiation bar and rads per second).
     * HUDMainMenu::Create stores it at the given site and sets its x and y
     * from the screen size; no other HUD code moves it. See
     * findings/hud.md §12.
     */
    constexpr uintptr_t HudRadiationMeter = 0x11C;
    constexpr uintptr_t HudRadiationMeterStoreSite = 0x0076CB86;
    constexpr uint8_t   HudRadiationMeterStore[]   = { 0x8B, 0x0D, 0xC0, 0x96, 0x1D, 0x01, 0x89, 0x81, 0x1C, 0x01, 0x00, 0x00 };

    /**
     * SneakMeter group ([HIDDEN], [CAUTION], [DANGER] or [DETECTED] while
     * the player sneaks). HUDMainMenu::Create stores it at the given site
     * and sets its x and y from the screen size, at the top of the screen,
     * in the middle; HUDMainMenu::SetMenuMode only sets whether it is
     * visible. See findings/sneak.md.
     */
    constexpr uintptr_t HudSneakMeter = 0x130;
    constexpr uintptr_t HudSneakMeterStoreSite = 0x0076D419;
    constexpr uint8_t   HudSneakMeterStore[]   = { 0x8B, 0x0D, 0xC0, 0x96, 0x1D, 0x01, 0x89, 0x81, 0x30, 0x01, 0x00, 0x00 };

    /**
     * BreathMeter group: a 64 x 64 model tile (Interface\HUD\AirTimer01.NIF)
     * that HUDMainMenu::UpdateBreathMeter (0x0077E4F0) fades in while the
     * player's head is under water and winds down with the breath left.
     * HUDMainMenu::Create stores it at the given site and puts it 80 units
     * below the sneak meter, in the middle of the screen; nothing else
     * moves it. See findings/hud.md §18.
     */
    constexpr uintptr_t HudBreathMeter = 0x148;
    constexpr uintptr_t HudBreathMeterStoreSite = 0x0076E485;
    constexpr uint8_t   HudBreathMeterStore[]   = { 0x8B, 0x15, 0xC0, 0x96, 0x1D, 0x01, 0x89, 0x82, 0x48, 0x01, 0x00, 0x00 };

    /**
     * HUDMainMenu fields holding the HUD groups shown on the hands: HitPoints
     * (health bar and compass), ActionPoints (action points, ammunition and
     * weapon condition), with AmmoTypeLabel and CNDArrows, which are placed
     * inside the ActionPoints group's rectangle, and Info (interaction prompt)
     */
    constexpr uintptr_t HudHitPoints     = 0x118;
    constexpr uintptr_t HudActionPoints  = 0x114;
    constexpr uintptr_t HudAmmoTypeLabel = 0x15C;
    constexpr uintptr_t HudConditionArrows = 0x180;
    constexpr uintptr_t HudInfo          = 0x138;

    /**
     * Traits of a tile's rectangle, in interface units, read with
     * TileGetFloat: x and y relative to the parent, width and height.
     * HUDMainMenu::Create sets those of the HUD groups from the screen size
     * and safe zone, with the HUD menu's own tile at the origin, see
     * findings/hud.md §9.
     */
    constexpr uint32_t  TileTraitX      = 0xFA1;
    constexpr uint32_t  TileTraitY      = 0xFA2;
    constexpr uint32_t  TileTraitHeight = 0xFB0;
    constexpr uint32_t  TileTraitWidth  = 0xFB1;

    /**
     * What a HUD group actually draws (VrHudLayers::groupContent), see
     * findings/hud.md §15. Tile::GetRealX/Y (0x00A013D0/0x00A01440) add to
     * a tile's x and y those of each ancestor whose locus trait is set.
     * TileText::MakeNode (0x00A21AF0) stores the size of the laid out text
     * in the width and height traits, and Font::GetLineOffsets (0x00A12370)
     * centres a line on x when (justify & 0xF) == 2 and ends it there when
     * it is 4. GetType (vtable slot TileGetTypeSlot): 0x386 image, 0x387 text.
     */
    constexpr uint32_t  TileTraitLocus        = 0xFA8;
    constexpr uint32_t  TileTraitAlpha        = 0xFA9;
    constexpr uint32_t  TileTraitJustify      = 0xFB7;
    constexpr uint32_t  TileJustifyMask       = 0xF;
    constexpr uint32_t  TileJustifyCentre     = 2;
    constexpr uint32_t  TileJustifyRight      = 4;
    constexpr uint32_t  TileTypeText          = 0x387;

    /**
     * Interface::GetActivateREFR, __cdecl without arguments: the reference
     * the player would activate (InterfaceManager+0xFC), whose name and
     * action the HUD's Info group shows, or null. Checked against its first
     * bytes (push ebp / mov ebp,esp / call GetSingleton / test eax,eax / jz).
     */
    constexpr uintptr_t GetActivateRef = 0x00703350;
    constexpr uint8_t   GetActivateRefPrologue[] = { 0x55, 0x8B, 0xEC, 0xE8, 0xB8, 0x3E, 0xDB, 0xFF, 0x85, 0xC0, 0x74, 0x21 };

    /**
     * ViewCaster::FindActivateREFR, __thiscall on the ViewCaster at
     * InterfaceManager+0x13C, stack arguments (const NiPoint3* origin,
     * const NiPoint3* direction, float distance, float* hitDistance,
     * bool* fuzzy), ret 0x14, returns the reference or null. It sweeps a
     * sphere along the ray and takes the nearest thing to activate, or a
     * body near the ray when the ray misses (fuzzy). Called once from
     * InterfaceManager::RefreshActivateREFR (0x0070BC20), which passes its
     * own origin and direction variables: the water pick and the pick
     * location after the call use whatever they hold. See findings/hud.md §10.
     */
    constexpr uintptr_t FindActivateRef         = 0x00631D60;
    constexpr uintptr_t FindActivateRefCallSite = 0x0070C130;

    /**
     * ViewCaster::pFuzzyBody, the rigid body of the last fuzzy pick, which
     * the Z grab holds by. FindActivateREFR clears it first; checked
     * against that store (mov dword ptr [0x011CC5EC], 0).
     */
    constexpr uintptr_t FuzzyPickBody        = 0x011CC5EC;
    constexpr uintptr_t FuzzyPickBodyClear   = 0x00631DBF;
    constexpr uint8_t   FuzzyPickBodyClearBytes[] = { 0xC7, 0x05, 0xEC, 0xC5, 0x1C, 0x01, 0x00, 0x00, 0x00, 0x00 };

    /**
     * Button icon of the interaction prompt. The HUDMainMenu field holds the
     * Info group's justify_center_hotrect tile, whose "_xbox_button" trait
     * picks the gamepad button image (9 A, 11 X, ...). SetInfoForRef sets it
     * from the Activate control's binding, inlined at the given site, which
     * is checked (push 9 / push "_xbox_button" / call TextToTrait / ... /
     * mov ecx,[HudMainMenu] / mov ecx,[ecx+0x9C]). Tile::TextToTrait is
     * __cdecl (name) and returns TileTraitUnknown for an unknown name. See
     * findings/hud.md §9.2.
     */
    constexpr uintptr_t HudPromptButtonTile   = 0x9C;
    constexpr uintptr_t HudPromptIconSite     = 0x00777BFA;
    constexpr uint8_t   HudPromptIconCode[]   = { 0x6A, 0x09, 0x68, 0xD0, 0x34, 0x07, 0x01, 0xE8, 0x5A, 0x9C, 0x28, 0x00,
                                                  0x83, 0xC4, 0x04, 0x50, 0x8B, 0x0D, 0xC0, 0x96, 0x1D, 0x01,
                                                  0x8B, 0x89, 0x9C, 0x00, 0x00, 0x00 };
    constexpr uintptr_t TileTextToTrait       = 0x00A01860;
    constexpr uint8_t   TileTextToTraitPrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0xF6, 0xCD, 0xF1, 0x00 };
    constexpr uint32_t  TileTraitUnknown      = 0x80000000;
    constexpr char      PromptIconTraitName[] = "_xbox_button";

    /**
     * HUDMainMenu fields holding every top-level HUD group: ActionPoints,
     * HitPoints (with the compass), RadiationMeter, EnemyHealth, QuestReminder,
     * Region_Location, ReticleCenter, SneakMeter, Messages, Info, Subtitles,
     * Hokeys, XPMeter, BreathMeter, Explosive_positioning_rect,
     * crippled_limb_indicator, DDTIcon, DDTIconEnemy, AmmoTypeLabel,
     * HardcoreMode, DDTIcon (second), DDTIconEnemyAP, CNDArrows.
     */
    constexpr uintptr_t HudGroups[] = {
      0x114, 0x118, 0x11C, 0x120, 0x124, 0x128, 0x12C, 0x130, 0x134, 0x138, 0x13C,
      0x140, 0x144, 0x148, 0x14C, 0x150, 0x154, 0x158, 0x15C, 0x160, 0x170, 0x174,
      0x180,
    };

    /**
     * Tile::GetNode, which returns the NiNode* at Tile+0x2C, checked against
     * its first bytes (... add ecx,0x2C)
     */
    constexpr uintptr_t TileGetNode = 0x0056C7F0;
    constexpr uint8_t   TileGetNodePrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x4D, 0xFC, 0x83, 0xC1, 0x2C };
    constexpr uintptr_t TileNode = 0x2C;

    /**
     * NiAVObject flags. The game hides a tile's node from one interface pass
     * by setting the app-culled bit (RenderInterface does it for three menus).
     * The flag setter is checked against its first bytes (... mov edx,[ecx+0x30]).
     */
    constexpr uintptr_t ObjectSetFlag = 0x0043B370;
    constexpr uint8_t   ObjectSetFlagPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x0F, 0xB6, 0x45, 0x08,
                                                    0x85, 0xC0, 0x74, 0x11, 0x8B, 0x4D, 0xFC, 0x8B, 0x51, 0x30 };
    constexpr uintptr_t ObjectFlags         = 0x30;
    constexpr uint32_t  ObjectFlagAppCulled = 0x1;

    /** NiCamera layout */
    constexpr uintptr_t CameraWorldRotation    = 0x68;
    constexpr uintptr_t CameraWorldTranslation = 0x8C;
    constexpr uintptr_t CameraFrustum          = 0xDC;

    /**
     * Menu cursor, see findings/input.md (laser pointer).
     *
     * OSInputGlobals::Poll (__thiscall, no arguments) is called once per
     * frame from Main::OnIdle_PollControls. It reads the mouse into the
     * input object: the movement (lX, lY, lZ as int32) and the buttons
     * (one byte each, 0x80 when down). Logical button 0 is the left one
     * unless the buttons are swapped.
     */
    constexpr uintptr_t PollCallSite         = 0x0086F39E;
    constexpr uintptr_t Poll                 = 0x00A23010;
    constexpr uintptr_t InputMouseX          = 0x1B24;
    constexpr uintptr_t InputMouseY          = 0x1B28;
    constexpr uintptr_t InputMouseWheel      = 0x1B2C;
    constexpr uintptr_t InputMouseButtons    = 0x1B30;
    constexpr uintptr_t InputMouseSwapped    = 0x1B4C;

    /**
     * The buttons of the poll before (OSInputGlobals+0x1B38 holds the whole
     * mouse state before: movement, then the buttons). Poll copies the
     * current state there first, but only while the game has a mouse device:
     * with no mouse attached at start, it stays as it was. The interface
     * clicks on a release, current up and before down (GetMouseState).
     */
    constexpr uintptr_t InputMouseButtonsBefore = 0x1B44;

    /**
     * Controls::GetMouseAxis (__thiscall, axis, ret 4) returns the movement
     * of one mouse axis from the fields above, 3 being the wheel, and
     * InterfaceManager::Idle reads the wheel with it for the menus. yUI's
     * touchpad fix takes this call.
     */
    constexpr uintptr_t MouseWheelCallSite   = 0x0070CE9E;
    constexpr uintptr_t MouseAxis            = 0x00A239E0;

    /**
     * InterfaceManager::UpdateCursor (__thiscall, no arguments), called by
     * InterfaceManager::Update while the interface is in mouse mode. It
     * moves the cursor tile's node by the mouse movement, clamps it to the
     * interface and derives the cursor's screen position from it. The node
     * position is in interface units, centred: X right, Z up.
     */
    constexpr uintptr_t UpdateCursorCallSite = 0x0070CD31;
    constexpr uintptr_t UpdateCursor         = 0x007118D0;
    constexpr uintptr_t InterfaceCursorTile  = 0x28;
    constexpr uintptr_t InterfaceMenuStack = 0x114;

    /**
     * InterfaceManager+0xCC, the tile under the cursor (pOverTileTarget):
     * set by Update in mouse mode from PickMenus 0x007126C0, which only
     * returns tiles with the target trait, so null over nothing to click.
     */
    constexpr uintptr_t InterfaceOverTile    = 0xCC;
    constexpr uintptr_t NodeLocalTranslate   = 0x58;

    /**
     * Size of the interface in its own units (__cdecl, returns a float):
     * 960 high and as wide as the screen's aspect makes it, or 1280 wide
     * and taller on a portrait screen. VrInterfaceShape replaces both.
     */
    constexpr uintptr_t InterfaceWidth  = 0x00715D40;
    constexpr uintptr_t InterfaceHeight = 0x00715DA0;
    constexpr uint8_t   InterfaceSizePrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14, 0xE8 };

    /**
     * CalculateScaledHeight (__cdecl, returns a double): 1280 times the
     * height over the width of the default render target, the height in
     * units of the tiles that fade out (Tile::UpdateTile 0x00A04640 and
     * Tile::ReClipChildren 0x00A07A40 scale their scissor rectangles with
     * it). ida-gog.
     */
    constexpr uintptr_t InterfaceScaledHeight = 0x00706E90;
    constexpr uint8_t   InterfaceScaledHeightPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x30, 0xE8 };

    /**
     * Call of NiRenderer::GetScreenWidth (__thiscall, returns the width in
     * pixels) in InterfaceManager::InitSceneGraph (0x00712E90), which builds
     * the interface's orthographic camera: fAspectRatioRatio = width /
     * height / (4/3), frustum 1280 * fAspectRatioRatio units wide and always
     * 960 high. On a portrait screen it shows the middle of the 1280 units
     * the menus are laid out on. ida-gog.
     */
    constexpr uintptr_t InterfaceCameraWidthCallSite  = 0x00712FBB;
    constexpr uintptr_t InterfaceCameraHeightCallSite = 0x00712FDF;
    constexpr uintptr_t RendererScreenWidth          = 0x004DEE10;
    constexpr uintptr_t RendererScreenHeight         = 0x004DEE70;

    /** TESRenderer::GetScreenWidth and GetScreenHeight (__cdecl, return the window's size as int) */
    constexpr uintptr_t GameScreenWidth  = 0x004DC1F0;
    constexpr uintptr_t GameScreenHeight = 0x004DC200;

    /**
     * fmul qword ptr [dbl_01078128] (4/3) in FORenderedMenu::Pick (0x007FB790)
     * and FOPipboyManager::CheckOrangeButtonsClicked (0x007F8720): the point
     * picked on a rendered menu's screen (terminal, hacking, Reflectron, the
     * Pip-Boy) becomes fPipBoyMouseX = u * height * 4/3 pixels, i.e. the
     * 1280 units of a landscape window. InterfaceManager::PickMenus
     * (0x007126C0) casts it through the window (NiCamera::WindowPointToRay
     * divides by the target's width) and GetPipboyMouseX (0x007697F0) turns
     * it into units with the window's width: on a window narrower than 4:3
     * the pick lands to the right of the pointed point. ida-gog.
     */
    constexpr uintptr_t RenderedMenuPickAspectSite = 0x007FB9B0;
    constexpr uintptr_t PipBoyPickAspectSite       = 0x007F88EE;
    constexpr uint8_t   PickAspectInstruction[]    = { 0xDC, 0x0D, 0x28, 0x81, 0x07, 0x01 };

    /**
     * The Pip-Boy's mouse pick, see findings/pipboy.md §9. RenderPipBoy
     * calls FOPipboyManager::CheckOrangeButtonsClicked (__thiscall: pressed,
     * released, float* x, float* y, uint32_t* tab; returns whether the
     * screen was hit) at PipBoyButtonsPickCallSite, after its update of the
     * first-person model, then hands the results to
     * InterfaceManager::SetQueuedPipboyTab (bOverPipBoyScreen,
     * fPipBoyMouseX/Y, iPipboyMenuToSet), which InterfaceManager::Idle uses
     * on its next update. The function casts NiCamera::WindowPointToRay
     * (__thiscall: x, y, NiPoint3* origin, NiPoint3* direction, target)
     * through the cursor at the two PipBoyScreenRayCallSites, picks the
     * screen (texture point) with the first and the three tab buttons (a
     * press, then a release on the same one, gives the tab) with the second.
     * The screen is FORenderedMenu +0x04 (NiTriShape), the buttons
     * FOPipboyManager +0xE8 (three NiTriStrips*). Checked in ida-gog.
     */
    constexpr uintptr_t PipBoyButtonsPickCallSite   = 0x008763EA;
    constexpr uintptr_t CheckPipBoyButtons          = 0x007F8720;
    constexpr uintptr_t PipBoyScreenRayCallSites[]  = { 0x007F8876, 0x007F89BD };
    constexpr uintptr_t CameraWindowPointToRay      = 0x00A71080;
    constexpr uintptr_t RenderedMenuScreen          = 0x04;
    constexpr uintptr_t PipBoyTabButtons            = 0xE8;
    constexpr uint32_t  PipBoyTabButtonCount        = 3;

    /**
     * The screen is whatever NiGeometry FOPipboyManager::InitModels
     * (0x007F8BA0) finds under "pipboyscreen" (DynamicCast to NiGeometry,
     * NiTriStrips in the vanilla model): its NiGeometryData, told by its
     * RTTI (ms_RTTI named in ida-gog), gives the texture coordinates
     * (NiPoint2*, m_pkTexture) beside the vertices. The game picks it with
     * texture coordinates, so its vertex data is kept on the CPU.
     */
    constexpr uintptr_t NiGeometryDataRtti          = 0x011F4884;
    constexpr uintptr_t GeometryDataTexCoords       = 0x2C;

    /**
     * The Pip-Boy's map, dragged and zoomed by the finger, see
     * findings/pipboy.md §9.2. MapMenu is menu 0x3FF (MapMenu::DoGamepad
     * checks it with IsTopMenu), its instance MapMenu::pMe; uiCurrentPage
     * +0x80 is 32 on the local map and 33 on the world map, pMapTile +0x84
     * the map image's tile. The gamepad's stick drags the map in
     * MapMenu::DoGamepad (0x00799790): Tile::Set (TileSetFloat) of
     * DragStartX/Y to 1, then Tile::Poke (set, then set to 0) of
     * DragDeltaX/Y by the move in menu units, which the map's x and y add
     * (menus/main/map_menu.xml); DragStartX/Y back to -1 once it stops.
     * MapMenu::ZoomMap (__thiscall: bool in, float factor) zooms, by 1.1 per
     * wheel notch (MapMenu::DoWheelMove 0x0079C530).
     * InterfaceManager::GetPipboyMouseX/Y (__thiscall, return a double) give
     * the point of the Pip-Boy's pick in menu units. pMapMarker +0xD4 is the
     * location marker under the map's cursor, which a click on the map
     * travels to: MapMenu::DetectHoveredMarker (0x00799DC0) sets it every
     * frame of the mouse mode from the cursor's highlight box, and
     * MapMenu::DoClick (0x00796FD0) with the map tile's id (2 local, 4
     * world) clicks it. The custom marker is only placed by the right mouse
     * button (MapMenu::DoIdle 0x0079A130) or the gamepad's X. In mouse
     * mode the travel question opens only on the world map and only if the
     * map tile's x and y still equal kClickStartPos +0x120 (NiPoint2), which
     * MapMenu::DoDownClick (0x00798480) stores at the press. ida-gog.
     */
    constexpr uint32_t  MapMenuId                = 0x3FF;
    constexpr uintptr_t MapMenuInstance          = 0x011DA368;
    constexpr uintptr_t MapMenuPage              = 0x80;
    constexpr uintptr_t MapMenuMapTile           = 0x84;
    constexpr uintptr_t MapMenuHoveredMarker     = 0xD4;
    constexpr uintptr_t MapMenuClickStart        = 0x120;
    constexpr uint32_t  MapMenuLocalMapPage      = 32;
    constexpr uint32_t  MapMenuWorldMapPage      = 33;
    constexpr uint32_t  TileDragStartX           = 0xFEA;
    constexpr uint32_t  TileDragStartY           = 0xFEB;
    constexpr uint32_t  TileDragDeltaX           = 0xFEE;
    constexpr uint32_t  TileDragDeltaY           = 0xFEF;
    constexpr uintptr_t MapMenuZoom              = 0x0079C5A0;
    constexpr uint8_t   MapMenuZoomPrologue[]    = { 0x55, 0x8B, 0xEC, 0x81, 0xEC, 0x48, 0x01, 0x00, 0x00, 0x56, 0x89, 0x4D };
    constexpr float     MapMenuWheelZoom         = 1.1f;
    constexpr uintptr_t PipBoyMouseX             = 0x007697F0;
    constexpr uintptr_t PipBoyMouseY             = 0x007983C0;

    /**
     * The highlight of the tile under the mouse, see findings/pipboy.md
     * §9.3. InterfaceManager::Idle (0x0070C4A0) sets the mouseover trait
     * (0xFC3, Tile::Set at 0x0070D46B) of the tile PickMenus returns and
     * keeps it in pOverTileTarget (+0xCC) and its menu in pOverTileMenu
     * (+0xD0); pMouseOverTarget (+0xBC) is the focus, which the gamepad
     * moves with SetCurrentFocusTarget (0x00715860, clears the hovered
     * tile's trait). In mouse mode it clears the trait only when another
     * pick differs, and picks only while the cursor moves: a cursor left
     * still keeps the last tile lit (super_text_box.xml draws its box
     * while mouseover is 1). Tile deletion nulls +0xCC/+0xD0
     * (Interface::TileIsBeingDeleted 0x00706C20). ida-gog.
     */
    constexpr uintptr_t InterfaceOverMenu        = 0xD0;
    constexpr uint32_t  TileMouseover            = 0xFC3;
    constexpr uint8_t   PipBoyMousePrologue[]    = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14, 0x89, 0x4D, 0xFC, 0x8B, 0x45, 0xFC };

    /**
     * Calls of TESRenderer::GetScreenWidth (GameScreenWidth) where the game
     * derives a shape from the window, for a 4:3 or wider window. ida-gog.
     * - ScreenShot::TakeSaveGameScreenShot (0x00878F60, every save through
     *   TESSaveLoadGame::SaveHeader 0x00861130): it reads height * H / W rows
     *   of a capture that is height rows high, past its end on a window
     *   taller than wide;
     * - BGSSaveLoadHeader::SaveHeader (0x0084D4B0, two calls): the size of
     *   the same capture;
     * - the cameras of the menus' 3D scenes, frustum height from H / W:
     *   HUDMainMenu::Create3DCamera (0x0077EE50, scope overlay),
     *   LockPickMenu::Create3DCamera (0x0078E900), LoveTesterMenu::SetupCamera
     *   (0x007945F0), BlackJackMenu::SetupCamera (0x007C2180),
     *   SPECIALBookMenu::InitCamera (0x007C99C0),
     *   FORenderedMenuRaceSex::Initialize (0x007FC970) and
     *   FORenderedTerminal::Initialize (0x007FEEB0);
     * - CreditsMenu::Create (0x0075F2A0): moves a tile when H / W is not 0.75.
     */
    constexpr uintptr_t WindowShapeScreenWidthCallSites[] = {
      0x008790ED, 0x0084D58B, 0x0084D6D9,
      0x0077EF9A, 0x0078EA1D, 0x00794743, 0x007C22A6, 0x007C9B13, 0x007FD200, 0x007FF342,
      0x0075F51D,
    };

    /**
     * Calls of NiRenderer::GetScreenWidth (RendererScreenWidth) where the game
     * builds a camera from the window's aspect. ida-gog.
     * - TESTerrainLODManager::UpdateGrassForCell (0x0057D4F0): the frustum
     *   that chooses the grass to update, width times 0.75 / (H / W);
     * - BGSCameraShot::Update (0x0058CF60): the frustum of a camera shot,
     *   width times W / H / (4/3).
     */
    constexpr uintptr_t WindowShapeRendererWidthCallSites[] = { 0x0057D669, 0x0058D3F5 };

    /**
     * Interface::GetRealScreenWidth (__cdecl, returns a double) and its call
     * in LoadingMenu::_Create (0x007890E0), which gives the loading menu's
     * tile the window's W / H as user0. ida-gog.
     */
    constexpr uintptr_t InterfaceRealScreenWidth       = 0x00706E40;
    constexpr uintptr_t LoadingMenuScreenWidthCallSite = 0x0078965F;

    /**
     * Call of Interface::GetRealScreenWidth in InterfaceManager::PickMenus
     * (0x007126C0), followed by `call retn1280.0` (0x00706E80) and fdivr:
     * with the cursor over a rendered menu (bUsePipboyMode and
     * bMouseOverRenderedMenu), the clip test of a picked tile with `clips`
     * multiplies its scissor rectangle (TileShaderProperty::kScissorRect)
     * by this width over 1280 and tests fPipBoyMouseX/Y (window pixels)
     * against it. The rectangle is in pixels of the rendered menu's texture,
     * 1280 wide and CalculateScaledHeight high: the Pip-Boy's menus
     * (InventoryMenu, StatsMenu, MapMenu, RepairMenu, ItemModMenu::Create)
     * and FORenderedMenu::OnMenuOpen set Menu::bForceFadeOut (+0x1C, through
     * 0x00867A20, named Menu::SetByte1CToOne), so Tile::UpdateTile
     * (0x00A04640) scales it by retn1280 and CalculateScaledHeight over the
     * interface's size, and TileShader::SetupGeometryConstants (0x00BCA980)
     * applies it as it is to the texture. The game's one factor fits both
     * axes only while the texture has the window's shape. ida-gog.
     */
    constexpr uintptr_t PickMenusClipScaleCallSite     = 0x00712BA3;

    /**
     * The clip test's top and bottom in PickMenus: `fmul dword ptr
     * [ebp-0x98]` (the width over 1280 above) at these two sites, before the
     * rectangle's top (ebp-0x90) and bottom (ebp-0x88) are stored. ida-gog.
     */
    constexpr uintptr_t PickClipTopSite                = 0x00712BF3;
    constexpr uintptr_t PickClipBottomSite             = 0x00712C0A;
    constexpr uint8_t   PickClipScaleInstruction[]     = { 0xD8, 0x8D, 0x68, 0xFF, 0xFF, 0xFF };

    /**
     * InterfaceManager::PickMenus (__thiscall, bool abExactTargetOnly,
     * returns the Tile under the mouse that has the target trait, or null),
     * called once per InterfaceManager::Idle (0x0070C4A0) while the mouse
     * moves. With bUsePipboyMode and bMouseOverRenderedMenu (+0x170) it
     * picks at fPipBoyMouseX/Y (+0x4AC/+0x4B0, the rendered menu's window
     * pixels: u * height * 4/3, v * height, see RenderedMenuPickAspectSite)
     * instead of the cursor. InterfaceRealScreenHeight
     * (InterfaceManager::GetRealScreenHeight, __cdecl, returns a float in
     * st0) is the height those pixels use. ida-gog.
     */
    constexpr uintptr_t PickMenusCallSite              = 0x0070CEF1;
    constexpr uintptr_t InterfacePickMenus             = 0x007126C0;
    constexpr uintptr_t InterfaceMouseOverRenderedMenu = 0x170;
    constexpr uintptr_t InterfacePipBoyMouseX          = 0x4AC;
    constexpr uintptr_t InterfacePipBoyMouseY          = 0x4B0;
    constexpr uintptr_t InterfaceRealScreenHeight      = 0x00706E20;
    constexpr uint8_t   InterfaceRealScreenHeightPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0xE8 };

    /**
     * RadialTile's hit test (vtable 0x01095750, slot 5 = Tile::Unk_05,
     * __thiscall (float x, float y) in window pixels, returns bool, retn 8),
     * called by InterfaceManager::PickMenus (0x007126C0) for the tile under
     * the cursor. It scales both coordinates by the menus root's width over
     * Interface::GetRealScreenWidth, then tests the angle and distance from
     * the centre in user0..user5. Only the companion wheel's slices are
     * radial tiles. ida-gog.
     */
    constexpr uintptr_t RadialTileContainsSlot = 0x01095764;
    constexpr uintptr_t RadialTileContains     = 0x00A216B0;

    /**
     * BSTextureManager::LookupTextureParameters (0x00B6C2C0), cases
     * TEX_INTERFACE_FIRST / TEX_INTERFACE_TEMP and TEX_INTERFACE_RACESEXMENU:
     * the rendered menus' textures (terminal and Pip-Boy screens, the
     * Reflectron's face) are 1280 wide and 1280 * H / W high, from the
     * default render target group's size. At each site the edi = group,
     * `mov eax, [edx+GetWidth]; push 0; mov ecx, edi; call eax`. ida-gog.
     */
    constexpr uintptr_t InterfaceTextureWidthSites[] = { 0x00B6CD75, 0x00B6CF0C };
    constexpr uint8_t   InterfaceTextureWidthCall[]  = {
      0x8B, 0x82, 0x8C, 0x00, 0x00, 0x00, 0x6A, 0x00, 0x8B, 0xCF, 0xFF, 0xD0 };
    constexpr uintptr_t RenderTargetGroupGetWidth  = 0x8C;
    constexpr uintptr_t RenderTargetGroupGetHeight = 0x90;

    /** Menus driven by the sticks, where the pointer is off */
    constexpr uint32_t  VatsMenuId = 0x420;

    /**
     * Pip-Boy render, see findings/pipboy.md §3.
     *
     * When the Pip-Boy opens, Main::Swap renders the world once, mono and
     * blurred, into a background texture (0x00871DC0, __thiscall on Main
     * without arguments, called at the first site) and sets the flag
     * 0x011DEA29. While that flag is set, Swap draws the rendered menu
     * through LaTerreur::Render (__thiscall on Main: target, rendered menu
     * flag, flag; called with zeros at the world branch's site). The
     * rendered-menu render (0x008707C0) initialises its render target
     * (__thiscall on Main, four stack arguments, returns the target), draws
     * the frozen background (DrawWorld_CopyMenuBG, __thiscall on Main: image
     * space manager, renderer, multisampling, destination), the first-person
     * model and finally the Pip-Boy screen (RenderPipBoy, __thiscall on
     * Main: screen geometry, renderer).
     */
    constexpr uintptr_t PipBoyBackgroundCallSite   = 0x0087000F;
    constexpr uintptr_t MenuBackgroundReady        = 0x011DEA29;

    /**
     * FORenderedMenuRaceSex::OnMenuOpen (0x007FD6C0) captures the same
     * frozen background, with Main in ECX, as soon as the character
     * creation opens. See findings/menu-scenes.md.
     */
    constexpr uintptr_t RaceSexBackgroundCallSite  = 0x007FD6F6;

    /**
     * TESMain::OnIdle captures the same frozen background each time an hour
     * passes in the sleep and wait menu (SleepWaitMenu::UpdateSleeping
     * returned true), with Main in ECX. See findings/menu-scenes.md.
     */
    constexpr uintptr_t SleepWaitBackgroundCallSite = 0x0086ED86;
    constexpr uintptr_t PipBoyBackground           = 0x00871DC0;
    constexpr uintptr_t WorldRenderCallSite        = 0x00870244;
    constexpr uintptr_t Render                     = 0x008706B0;
    constexpr uintptr_t IsPipBoyOpen               = 0x007079B0;
    constexpr uintptr_t RenderedMenuTargetCallSite = 0x0087086B;
    constexpr uintptr_t InitRenderTexture          = 0x00872F50;
    constexpr uintptr_t RenderedMenuBackgroundCallSite = 0x00870887;
    constexpr uintptr_t CopyMenuBackground         = 0x00874B90;
    constexpr uintptr_t PipBoyScreenCallSite       = 0x008709AA;
    constexpr uintptr_t RenderPipBoy               = 0x008761E0;

    /**
     * Pieces of the world render that Main::Swap's normal path calls
     * (LaTerreur::RenderSubfonction, 0x00870BD0), used to draw the live
     * world behind the Pip-Boy instead of the frozen background. The same
     * recipe as the Real-Time Menus plugin, which targets this executable,
     * without its image space pass: the rendered-menu render applies it.
     * All __thiscall on Main unless noted:
     * - DrawWorld_Init, returns the sun;
     * - DrawWorld_UpdateWater;
     * - DrawWorld_RestartRenderTexture (target, multisampling, clear flags);
     * - DrawWorld_DrawScene (sun, draw hands, wireframe, VATS);
     * - DrawWorld_Refraction and DrawWorld_DoDepth (accumulator, target);
     * - IsMultisampling, IsRefractionEnabled and the ImageSpaceManager
     *   singleton: __cdecl without arguments;
     * - RefractivePassCount: __thiscall on the world accumulator (Main+0x88);
     * - ImageSpaceManager::GetEffect (__thiscall, effect id, 4 is depth of
     *   field) and the effect's DoDepth (__thiscall, reads +0x70);
     * - ShadowSceneNode::IsWireframe: __thiscall on the world shadow scene
     *   node (first entry of 0x011F91C8).
     */
    constexpr uintptr_t DrawWorldInit            = 0x00872B00;
    constexpr uintptr_t DrawWorldUpdateWater     = 0x008727D0;
    constexpr uintptr_t DrawWorldRestartTarget   = 0x00874B50;
    constexpr uintptr_t DrawWorldDrawScene       = 0x00873200;
    constexpr uintptr_t DrawWorldRefraction      = 0x00874920;
    constexpr uintptr_t DrawWorldDoDepth         = 0x00875E40;
    constexpr uintptr_t IsMultisampling          = 0x004DC310;
    constexpr uintptr_t IsRefractionEnabled      = 0x005B9B00;
    constexpr uintptr_t ImageSpaceManagerSingleton = 0x004E3270;
    constexpr uintptr_t RefractivePassCount      = 0x00B63A90;
    constexpr uintptr_t ImageSpaceGetEffect      = 0x004EBBC0;
    constexpr uintptr_t ImageSpaceDoDepth        = 0x00871220;
    constexpr uint32_t  ImageSpaceDepthOfField   = 4;
    constexpr uintptr_t IsWireframe              = 0x00870770;
    constexpr uintptr_t ShadowSceneNodes         = 0x011F91C8;
    constexpr uintptr_t MainWorldAccumulator     = 0x88;

    /**
     * Decals of the world accumulator (findings/render.md, Decals). The
     * console's ToggleDecalRendering (TDR, 0x005D7850) flips the byte at
     * AccumulatorRenderDecals of the accumulator held at Main+0x88, and
     * BSShaderAccumulator::RenderBlendedDecals returns at once while it is
     * 0: neither the decal meshes placed in the world (road markings, grime
     * on walls) nor bullet holes and blood are drawn. The prologue holds the
     * byte's offset (cmp byte [esi+0x16C], 0).
     */
    constexpr uintptr_t RenderBlendedDecals      = 0x00B64E30;
    constexpr uint8_t   RenderBlendedDecalsPrologue[] = {
      0x51, 0x56, 0x8B, 0xF1, 0x80, 0xBE, 0x6C, 0x01, 0x00, 0x00, 0x00,
    };
    constexpr uintptr_t AccumulatorRenderDecals  = 0x16C;

    /** Clear flags of NiRenderer: back buffer 1, depth 4 */
    constexpr uint32_t  ClearBackAndDepth = 5;
    constexpr uint32_t  ClearDepth        = 4;

    /**
     * DrawWorld_DrawScene reads iNumHWThreads (Setting::Int, __thiscall on
     * the setting, returns a pointer to its value) at this site and, above
     * 1, hands rendering back to the AI threads. Its normal caller has
     * synchronised the render threads for that; the rendered-menu render
     * has not, so the value reads 0 while the VR layer draws the world there.
     */
    constexpr uintptr_t DrawSceneThreadsCallSite = 0x008743B0;

    /**
     * Calls of the world render (LaTerreur::RenderSubfonction, 0x00870BD0)
     * that the VR layer times per eye, see findings/render.md "Passes drawn
     * per eye". All __thiscall on Main:
     * - DrawWorld_UpdateWater (no stack argument): water reflections from
     *   the world camera (TESWaterSystem::UpdateWaterSystem);
     * - DrawWorld_UpdateOffscreenBuffers (no stack argument): chooses the
     *   actors that cast shadows, culls them against the world camera and
     *   draws their shadow maps (ShadowSceneNode::UpdateDynamicShadows),
     *   then the Pip-Boy's offscreen menu;
     * - DrawWorld_DrawScene (sun, draw hands, wireframe, VATS);
     * - the first-person render (renderer, geometry, sun, target);
     * - DrawWorld_ImageSpace (multisampling, target, renderer, destination).
     * Both update functions also step the render threads' stages, which only
     * do something with bMTRendering:Display set (byte below, 0 by default).
     */
    constexpr uintptr_t WaterPassCallSite        = 0x00870C29;
    constexpr uintptr_t ShadowPassCallSite       = 0x00870C3C;
    constexpr uintptr_t DrawWorldShadows         = 0x00871290;
    constexpr uintptr_t ScenePassCallSite        = 0x00870E18;
    constexpr uintptr_t FirstPersonPassCallSite  = 0x00870F74;
    constexpr uintptr_t DrawWorldFirstPerson     = 0x00875110;

    /**
     * The first-person render starts by clearing the depth buffer:
     * ClearBuffer (__thiscall on the renderer: NiRect<float>* rect, flags;
     * ret 8) with flag 4, CLEAR_ZBUFFER, called at this site. Both passes
     * use the world camera's near and far planes (SceneGraph::SetCameraFOV
     * sets the same ones for either field of view) and the same render
     * target, so without the clear the model is tested against the world's
     * depth. See findings/grab.md §14.
     */
    constexpr uintptr_t FirstPersonDepthClearSite = 0x008751C6;
    constexpr uintptr_t RendererClearBuffer       = 0x007148C0;
    constexpr uint32_t  ClearDepthBuffer          = 4;
    constexpr uintptr_t ImageSpacePassCallSite   = 0x008710E4;
    constexpr uintptr_t DrawWorldImageSpace      = 0x00875FD0;
    constexpr uintptr_t MultiThreadedRendering   = 0x011F94B4;
    constexpr uintptr_t SettingInt               = 0x0043D4D0;

    /**
     * The first-person model is drawn with its root's translation set to
     * this point (also pushed by PlaceCamera at FirstPersonZeroSite), so
     * that it sits near the origin. RenderPipBoy updates the model there
     * again and moves the world camera into that space.
     */
    constexpr uintptr_t FirstPersonDrawOrigin = 0x011F426C;

    /**
     * Sky placement, see findings/sky.md. DrawWorld_Init (above) moves the
     * sky root and the weather root (NiNode* globals) to the camera root's
     * translation at the start of the world render. Its calls in the world
     * render and the wireframe render.
     */
    constexpr uintptr_t DrawWorldInitCallSites[] = { 0x00870C1E, 0x00870A56 };
    constexpr uintptr_t SkyRoot                  = 0x011DEB34;
    constexpr uintptr_t WeatherRoot              = 0x011DEDA4;

    /**
     * Sun glare, see findings/sky.md. DrawWorld_Init returns the Sun; its
     * glare billboard (NiBillboardNode*) is at SunGlareNode. The billboard
     * face mode is stored in the low bits of the 16-bit flags at
     * BillboardFlags (NiBillboardNode::SetMode 0x0051D000).
     */
    constexpr uintptr_t SunGlareNode             = 0x0C;
    constexpr uintptr_t BillboardFlags           = 0xAC;
    constexpr uint16_t  BillboardModeMask        = 0x7;
    constexpr uint16_t  BillboardAlwaysFaceCenter = 3;

    /**
     * SpeedTree leaf cards, see findings/render.md. The leaf shader's
     * SetupTransformations (0x00BB25D0) calls UpdateScaleAdjustment, which
     * copies the columns 2 (right) and 1 (up) of BSShaderManager::pCamera's
     * world rotation into the BillboardRight and BillboardUp vertex constants
     * (float4, part of SpeedTreeLeafShader::Const::GroupedConstants, register
     * c11 onwards). Its only call. The leaf geometry being drawn is the first
     * member of BSShaderManager::pCurrentRenderPass (SetupGeometryConstants
     * 0x00BB2760).
     */
    constexpr uintptr_t LeafScaleAdjustment         = 0x00BB1A90;
    constexpr uintptr_t LeafScaleAdjustmentCallSite = 0x00BB26B0;
    constexpr uintptr_t LeafBillboardRight          = 0x01200638;
    constexpr uintptr_t LeafBillboardUp             = 0x01200648;
    constexpr uintptr_t ShaderCurrentRenderPass     = 0x011F91E0;

    /**
     * Settings pages of the start menu, see findings/options-menu.md. The
     * menu builds its pages from two global arrays of option objects, filled
     * by CreateMenuElements; an option's mask selects the page it shows on.
     *
     * - StartMenuGlobal: StartMenu*, null when no start menu exists;
     * - the option array and the user option array, and their append
     *   function (__thiscall on the array, one stack argument: a pointer to
     *   the option pointer), called at ControlsOptionAppendCallSite for the
     *   Controls entry of the Settings list;
     * - OptionConstruct: __thiscall (text, callback, mask), objects are
     *   OptionSize bytes from the game's heap (HeapAllocate, __cdecl size);
     * - UserOptionConstruct: __cdecl (object, text, callback, mask, type,
     *   number of settings, arrow spacing, then one name per setting),
     *   objects are UserOptionSize bytes;
     * - PopulateOptions: __thiscall on the menu with a mask, shows the
     *   options of a page; SetListEnabled: __thiscall on a list box with a
     *   bool; the Settings list box is at StartMenuSettingsList;
     * - StartMenuFlags: bit StartMenuOptionsInitialised is set once the
     *   option callbacks were run to initialise their values;
     * - the tile of the menu holds the page's _center_x, copied from the
     *   Gameplay page's trait (PageCenterTraitGameplay);
     * - Tile::GetFloat and Tile::SetFloat: __thiscall on the tile with the
     *   trait (and a float and a bool); AddUserTrait: __cdecl (name, id);
     * - the option array holds OptionArrayCount pointers at OptionArrayData,
     *   each option's mask at OptionMask;
     * - StartMenu::_Create sets up the Settings list box with ListBoxInitialize
     *   (__thiscall on the list box: its tile, the item template name) at
     *   SettingsListInitCallSite. The first item added fixes the list's
     *   height to the tile's _number_of_visible_items (5 in start_menu.xml),
     *   which the game updates only after adding them, so a longer list is
     *   cut off (findings/options-menu.md §4);
     * - StartMenu::_Create sets the menu's in-game flag, then sorts the
     *   options into its lists with Option::IsForModes (__thiscall on the
     *   option with the modes, returns a bool in AL); the Settings list's
     *   call is at SettingsEntryModesCallSite (findings/options-menu.md §5);
     * - StartMenu::DisplayOption (__thiscall on the menu with the user
     *   option and its tile, null to look it up in the options list) writes
     *   the option's value into its row. StartMenu::DoIdle calls it after a
     *   click changes the value and before the option's callback, so the
     *   callback can set the value back and show it again
     *   (findings/options-menu.md §6);
     * - StartMenu::DoClick calls the callback at OptionCallback (void
     *   __cdecl()) of a clicked row, after disabling its list box; a user
     *   option has none. The pages' list box is at StartMenuOptionsList
     *   (findings/options-menu.md §7).
     */
    constexpr uintptr_t StartMenuGlobal              = 0x011DAAC0;
    constexpr uintptr_t OptionArray                  = 0x011DAB88;
    constexpr uintptr_t UserOptionArray              = 0x011DAB50;
    constexpr uintptr_t OptionArrayAppend            = 0x007CB2E0;
    constexpr uintptr_t ControlsOptionAppendCallSite = 0x007CCD02;
    constexpr uintptr_t OptionConstruct              = 0x007CE620;
    constexpr uintptr_t UserOptionConstruct          = 0x007D6350;
    constexpr uintptr_t HeapAllocate                 = 0x00401000;
    constexpr uintptr_t PopulateOptions              = 0x007D42B0;
    constexpr uintptr_t DisplayOption                = 0x007D4CE0;
    constexpr uintptr_t SetListEnabled               = 0x007D74F0;
    constexpr uintptr_t TileGetFloat                 = 0x00A011B0;
    constexpr uintptr_t TileSetFloat                 = 0x00A012D0;
    constexpr uintptr_t AddUserTrait                 = 0x00A00940;
    constexpr size_t    OptionSize                   = 0x10;
    constexpr size_t    UserOptionSize               = 0x30;
    constexpr uintptr_t StartMenuSettingsList        = 0xB4;
    constexpr uintptr_t StartMenuOptionsList         = 0x114;
    constexpr uintptr_t StartMenuTile                = 0x04;
    constexpr uintptr_t StartMenuFlags               = 0x1A8;
    constexpr uint32_t  StartMenuOptionsInitialised  = 0x20;
    constexpr uintptr_t UserOptionValue              = 0x14;
    constexpr uintptr_t UserOptionDefaultValue       = 0x18;
    constexpr uint32_t  OptionMaskSettingsList       = 0x04;
    constexpr uintptr_t OptionArrayData              = 0x04;
    constexpr uintptr_t OptionArrayCount             = 0x08;
    constexpr uintptr_t OptionCallback               = 0x08;
    constexpr uintptr_t OptionMask                   = 0x0C;
    constexpr uintptr_t ListBoxInitialize            = 0x0075A0D0;
    constexpr uintptr_t SettingsListInitCallSite     = 0x007CBBFD;
    constexpr uintptr_t OptionIsForModes             = 0x007CC5D0;
    constexpr uintptr_t SettingsEntryModesCallSite   = 0x007CBF27;
    constexpr char      VisibleItemsTraitName[]      = "_number_of_visible_items";
    constexpr uint32_t  PageCenterTraitGameplay      = 0x1005;
    constexpr char      CenterXTraitName[]           = "_center_x";

    /** First bytes of the functions above that the options page calls, checked before hooking */
    constexpr uint8_t   OptionConstructPrologue[]     = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B };
    constexpr uint8_t   UserOptionConstructPrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x18, 0xEA };
    constexpr uint8_t   PopulateOptionsPrologue[]     = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x44, 0x89, 0x4D };
    constexpr uint8_t   DisplayOptionPrologue[]       = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D, 0xF8, 0x83, 0x7D, 0x08, 0x00 };
    constexpr uint8_t   OptionArrayAppendPrologue[]   = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D };
    constexpr uint8_t   TileGetFloatPrologue[]        = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x89, 0x4D };
    constexpr uint8_t   TileSetFloatPrologue[]        = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x62, 0xCD };
    constexpr uint8_t   AddUserTraitPrologue[]        = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x94, 0xCC };
    constexpr uint8_t   OptionIsForModesPrologue[]    = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x45, 0xFC, 0x8B, 0x40, 0x0C };
    constexpr uint8_t   HeapAllocatePrologue[]        = { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x50, 0xE8 };
    constexpr uint8_t   SetListEnabledPrologue[]      = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x4E, 0xEA };
    constexpr uint8_t   ListBoxInitializePrologue[]   = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B };

    /**
     * The console, see findings/console.md.
     *
     * - ConsoleGlobal: MenuConsole*, null until the interface creates it;
     *   ConsoleVisible (char, > 0 while shown), the printed lines (a list of
     *   nodes: next, previous, then a BSStringT, pointer and 16-bit length),
     *   the index of the last line shown (ConsoleLastLine, lower while the
     *   output is scrolled up) and the command line's position
     *   (ConsoleTextX, ConsoleTextY, integers);
     * - OpenConsoleRequest: byte TESMain::OnIdle reads each frame; when set,
     *   it clears it and opens the console (Interface::OpenConsole);
     * - CloseConsole: Interface::CloseConsole, __cdecl without arguments;
     * - ConsoleKeyCallSite: InterfaceManager::Idle takes the first key
     *   typed in a frame in menu mode from ConsoleReadKey
     *   (GetKeyFromScancodeAndSetModifiers, __thiscall with the key state
     *   and the scan code, returns the key or 0) and gives it to
     *   MenuConsole::Idle while the console is shown;
     * - DebugTextGlobal: DebugText*, which holds the command line; the
     *   console's MenuConsole::Idle reads it back with GetDebugText
     *   (__thiscall: a buffer of DebugTextBufferSize bytes, x and y as
     *   floats, the alignment ConsoleTextAlignment; returns whether found).
     *   The text cursor is drawn in it as ConsoleCursorChar.
     */
    constexpr uintptr_t ConsoleGlobal          = 0x011D8CE8;
    constexpr uintptr_t ConsolePrintedLines    = 0x04;
    constexpr uintptr_t ConsolePrintedCount    = 0x0C;
    constexpr uintptr_t ConsoleLastLine        = 0x24;
    constexpr uintptr_t ConsoleTextX           = 0x30;
    constexpr uintptr_t ConsoleTextY           = 0x34;
    constexpr uintptr_t ConsoleVisible         = 0x38;
    constexpr uintptr_t ConsoleLineNodeText    = 0x08;
    constexpr uintptr_t OpenConsoleRequest     = 0x011DEA2F;
    constexpr uintptr_t SetOpenConsoleRequest  = 0x0070ED20;
    constexpr uintptr_t CloseConsole           = 0x00703DA0;
    constexpr uintptr_t ConsoleKeyCallSite     = 0x0070E02F;
    constexpr uintptr_t ConsoleReadKey         = 0x007154B0;
    constexpr uintptr_t DebugTextGlobal        = 0x011F33A8;
    constexpr uintptr_t GetDebugText           = 0x00A103E0;
    constexpr size_t    DebugTextBufferSize    = 0x800;
    constexpr int32_t   ConsoleTextAlignment   = 1;
    constexpr char      ConsoleCursorChar      = '|';

    /** First bytes of the console functions above; SetOpenConsoleRequest writes OpenConsoleRequest */
    constexpr uint8_t   SetOpenConsoleRequestBytes[] = { 0x55, 0x8B, 0xEC, 0x8A, 0x45, 0x08, 0xA2, 0x2F, 0xEA, 0x1D, 0x01 };
    constexpr uint8_t   CloseConsolePrologue[]       = { 0x55, 0x8B, 0xEC, 0xE8, 0x68, 0x34, 0xDB, 0xFF };
    constexpr uint8_t   ConsoleReadKeyPrologue[]     = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x89, 0x4D };
    constexpr uint8_t   GetDebugTextPrologue[]       = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x3C, 0x89, 0x4D };

    /**
     * The text field the game asks the player's name with (TextEditMenu,
     * menu 0x41B, opened by PlayerNameEntryMenu), see findings/name-entry.md.
     * Read in the GOG database (code addresses equal the Steam build's).
     *
     * - TextEditGlobal: TextEditMenu::pInstance, null unless the field is
     *   open (TextEditMenu::Close clears it before the menu fades out);
     * - TextEditTitle: the TileText of the question, its text in the trait
     *   TileTraitString (Tile::GetValue, see TileGetValue);
     * - TextEditText: the field's text, a BSStringT (characters, then a
     *   16-bit length), Windows-1252;
     * - TextEditActive: byte, the field takes keys.
     * InterfaceManager::Idle gives the key it reads at ConsoleKeyCallSite to
     * the frontmost menu's HandleKeyboardInput when the console does not
     * take it: the field inserts characters, handles the VrConsoleKey
     * editing codes, and Enter clicks OK when the game accepts the text.
     */
    constexpr uintptr_t TextEditGlobal           = 0x011DAEC4;
    constexpr uintptr_t TextEditTitle            = 0x30;
    constexpr uintptr_t TextEditText             = 0x34;
    constexpr uintptr_t TextEditActive           = 0x55;

    /**
     * The game's rendered terminal, which shows the console in 3D, see
     * findings/console.md §6. All checked in Ghidra on the Steam executable.
     *
     * - TerminalConstruct: FORenderedTerminal::FORenderedTerminal,
     *   __thiscall on TerminalSize bytes from the game's heap. Its vtable:
     *   Draw (+0x0C, target, clear flags, unused target), OnIdle (+0x14),
     *   Initialize (+0x24), OnMenuOpen (+0x30), OnMenuClose (+0x34), all
     *   __thiscall. Fields: screen geometry, model (the monitor), menu
     *   root node (NiPointer), menu tile, camera (NiCamera*), initialised
     *   flag;
     * - InterfaceManager fields: the menus root tile, the "in a rendered
     *   menu" flag and the current rendered menu;
     * - the XML of the console's tiles is stored with CompressAndStoreXML
     *   (__cdecl: name, text) and XmlCacheSetAt (__thiscall on XmlCache:
     *   name, storage), then read by TileReadFile (__thiscall on the parent
     *   tile: name), which frees the storage, and taken out of the cache
     *   again with XmlCacheRemoveAt (__thiscall on XmlCache: name). It finds
     *   the text in Tile::ParseFile (__cdecl: name, buffer, size), called at
     *   TileParseFileCallSite, which UI Organizer replaces by a parser that
     *   only reads files; TileGetChildByName (__thiscall: name), TileSetString
     *   (__thiscall: trait, text, propagate), traits below, a tile's
     *   destructor is vtable slot 0 (__thiscall, 1 frees);
     * - OffscreenInterfaceCallSite: DrawWorld_UpdateOffscreenBuffers calls
     *   UpdateOffscreenInterface (__cdecl) there, outside the renderer's
     *   frame; the rendered menu's Draw renders into InterfaceFxTexture
     *   (NiPointer<BSRenderedTexture>), borrowed from the texture manager
     *   (GetTextureManager __cdecl, BorrowRenderedTexture __thiscall:
     *   renderer, InterfaceFxTextureType, 0, 0, 0) and assigned with
     *   NiPointerAssign (__thiscall on the pointer: object); Main::Swap
     *   gives that texture back (ReturnRenderedTexture, __thiscall on the
     *   texture manager: texture) and clears the pointer at the end of each
     *   frame it draws, so the console keeps a texture of its own and lends
     *   it to InterfaceFxTexture only while it draws its screen;
     * - the debug text the console prints its lines and command line with
     *   is drawn under the node at InterfaceDebugTextRoot (NiNode*), which
     *   FORenderedMenu::Render culls for its own pass;
     * - DrawRenderedMenuParent and RenderPipBoy (above) draw the current
     *   rendered menu's model and screen with the menu's camera;
     * - the world's culling process (WorldSceneGraph holds the scene graph,
     *   its culling process at SceneGraphCuller) keeps the camera they set
     *   at CullerCamera;
     * - sComputersHeader1 and 2: the terminal's header lines (Setting*,
     *   text at SettingValue, above), whose address ComputersMenu::FinishIntro
     *   loads at ComputersHeaderUseSite.
     */
    constexpr uintptr_t TerminalConstruct          = 0x00705FE0;
    constexpr size_t    TerminalSize               = 0xF0;
    constexpr uintptr_t TerminalDraw               = 0x0C;
    constexpr uintptr_t TerminalOnIdle             = 0x14;
    constexpr uintptr_t TerminalInitialize         = 0x24;
    constexpr uintptr_t TerminalOnMenuOpen         = 0x30;
    constexpr uintptr_t TerminalOnMenuClose        = 0x34;
    constexpr uintptr_t TerminalScreen             = 0x04;
    constexpr uintptr_t TerminalModel              = 0x08;
    constexpr uintptr_t TerminalMenuRoot           = 0x14;
    constexpr uintptr_t TerminalMenuTile           = 0x18;
    constexpr uintptr_t TerminalCamera             = 0x24;
    constexpr uintptr_t TerminalInitialized        = 0x28;
    constexpr uintptr_t InterfaceMenusRoot         = 0x9C;
    constexpr uintptr_t InterfaceInRenderedMenu    = 0x168;
    constexpr uintptr_t InterfaceRenderedMenu      = 0x16C;
    constexpr uintptr_t CompressAndStoreXml        = 0x00A1CE70;
    constexpr uintptr_t XmlCacheSetAt              = 0x00A0C900;
    constexpr uintptr_t XmlCache                   = 0x011F34E0;
    constexpr uintptr_t XmlCacheRemoveAt           = 0x00A1E240;
    constexpr uintptr_t TileReadFile               = 0x00A01B00;
    constexpr uintptr_t TileParseFileCallSite      = 0x00A01B87;
    constexpr uintptr_t TileParseFile              = 0x00A01E20;
    constexpr uintptr_t TileGetChildByName         = 0x00A03DA0;
    constexpr uintptr_t TileSetString              = 0x00A01350;
    constexpr uint32_t  TileTraitVisible           = 0xFA3;
    constexpr uint32_t  TileTraitString            = 0xFC4;
    constexpr uintptr_t OffscreenInterfaceCallSite = 0x008719F8;
    constexpr uintptr_t UpdateOffscreenInterface   = 0x00871A50;
    constexpr uintptr_t InterfaceFxTexture         = 0x011DEC64;
    constexpr uintptr_t GetTextureManager          = 0x004A0EA0;
    constexpr uintptr_t BorrowRenderedTexture      = 0x00B6E110;
    constexpr uint32_t  InterfaceFxTextureType     = 0x2D;
    constexpr uintptr_t NiPointerAssign            = 0x0066B0D0;
    constexpr uintptr_t ReturnRenderedTexture      = 0x00B6DA10;
    constexpr uintptr_t InterfaceDebugTextRoot     = 0xA4;
    constexpr uintptr_t WorldSceneGraph            = 0x011DEB7C;
    constexpr uintptr_t SceneGraphCuller           = 0xB4;
    constexpr uintptr_t CullerCamera               = 0x0C;
    constexpr uintptr_t ComputersHeader1           = 0x011D3D78;
    constexpr uintptr_t ComputersHeader2           = 0x011D4978;

    /** First bytes of the functions above, checked before any is used */
    constexpr uint8_t   TerminalConstructPrologue[]    = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0xE8, 0x79, 0xF0, 0x00 };
    constexpr uint8_t   CompressAndStoreXmlPrologue[]  = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x6C, 0xC7, 0x45, 0xF4 };
    constexpr uint8_t   XmlCacheSetAtPrologue[]        = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x2C, 0x89, 0x4D, 0xD4 };
    constexpr uint8_t   XmlCacheRemoveAtPrologue[]     = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14, 0x89, 0x4D, 0xEC };
    constexpr uint8_t   TileReadFilePrologue[]         = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x19, 0xCE, 0xF1, 0x00 };
    constexpr uint8_t   TileGetChildByNamePrologue[]   = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0xC3, 0xCE, 0xF1, 0x00 };
    constexpr uint8_t   TileSetStringPrologue[]        = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x85, 0xCD, 0xF1, 0x00 };
    constexpr uint8_t   GetTextureManagerBytes[]       = { 0x55, 0x8B, 0xEC, 0xA1, 0xA8, 0x91, 0x1F, 0x01, 0x5D, 0xC3 };
    constexpr uint8_t   BorrowRenderedTexturePrologue[] = { 0x6A, 0xFF, 0x68, 0xB8, 0x89, 0xF2, 0x00 };
    constexpr uint8_t   ReturnRenderedTexturePrologue[] = { 0x6A, 0xFF, 0x68, 0xD0, 0x88, 0xF2, 0x00 };
    constexpr uint8_t   NiPointerAssignPrologue[]      = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x45, 0xFC };
    constexpr uint8_t   DrawRenderedMenuParentPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x38, 0x56, 0x89, 0x4D, 0xE0 };
    constexpr uint8_t   RenderPipBoyPrologue[]         = { 0x55, 0x8B, 0xEC, 0x81, 0xEC, 0xD0, 0x00, 0x00, 0x00 };
    constexpr uint8_t   ComputersHeaderUse[]           = { 0xB9, 0x78, 0x3D, 0x1D, 0x01 };
    constexpr uintptr_t ComputersHeaderUseSite         = 0x00758DCF;

    /**
     * The world terminal's keyboard on the console's monitor, see
     * findings/console.md §11. Found in the GOG database, bytes compared
     * with the Steam executable in Ghidra.
     *
     * - ModelLoaderLoadFile: ModelLoader::LoadFile, __thiscall on the
     *   loader (ModelLoaderSingleton, loaded at ModelLoaderSingletonUseSite):
     *   path, LOD fade type, assign shaders, 0, keep UVs, no use count;
     *   returns the model's cached root (NiNode*), which the references of
     *   the world may use directly, so it is cloned;
     * - ObjectClone: NiObject::Clone, __thiscall: cloning process, built by
     *   CloningProcessConstruct (__thiscall: scale) on CloningProcessSize
     *   bytes and destroyed by CloningProcessDestruct (__thiscall);
     * - ObjectGetController: NiObjectNET::GetController, __thiscall: RTTI,
     *   with NiControllerManager's (ControllerManagerRtti, pushed at
     *   ControllerManagerRttiUseSite);
     * - NiControllerManager: its flags (NiTimeController, ControllerActive
     *   set as NiTimeController::SetActive does), its sequences (NiTArray:
     *   items, used size);
     *   ActivateSequence (__thiscall: sequence, priority, start over,
     *   weight, ease in, time sync sequence), DeactivateSequence
     *   (__thiscall: sequence, ease out), DeactivateAll (__thiscall: ease
     *   out); StartAnimations (__cdecl: object) starts every controller;
     * - NiControllerSequence: name, end key time, last scaled time, offset
     *   (SequenceOffset above; -FLT_MAX starts it at the next update);
     * - NiControllerSequence: its text keys (NiTextKeyExtraData, held by
     *   a NiPointer at SequenceTextKeys: key count and array of 8-byte
     *   NiTextKey, time then text) and the scaled time of the update
     *   before the last (SequenceStartTime), read as
     *   BSAnimGroupSequence::PlaySounds (0x004EEF00) reads them. That
     *   function plays a sound with no reference as a 3D sound at the
     *   world's origin, out of hearing, so the fork plays the "Sound:"
     *   keys itself: DataHandlerGetSound (__thiscall on the data handler:
     *   editor ID) finds the TESSound;
     * - NiNode vtable: AttachChild (__thiscall: child, first free slot),
     *   DetachChild without result (__thiscall: child);
     * - NiAVObject: its collision object (NiPointer); NiUpdateData (time,
     *   then flags, the first one "update the controllers"), UpdateDataSize
     *   bytes, for ObjectUpdate;
     * - BSFadeNode: FadeNodeSetRange (__thiscall: near, far),
     *   FadeNodeTurnOff (__thiscall) and the LOD multiplier type, set as
     *   FORenderedTerminal sets them on its monitor (LodMultRenderedMenu);
     * - ShadowSceneNodeAddObject and ShadowSceneNodeRemoveObject
     *   (__thiscall: node) link a model's geometry with the lights of a
     *   shadow scene node, here the menu scene's
     *   (ShadowSceneNodes[MenuShadowSceneNode]);
     * - shader property (ObjectGetProperty, ShadePropertyType): its
     *   textures (array of texture arrays, [0][0] the base map), a texture's
     *   renderer data, and the Direct3D texture in it.
     */
    constexpr uintptr_t ModelLoaderLoadFile           = 0x00447080;
    constexpr uintptr_t ModelLoaderSingleton          = 0x011C3B3C;
    constexpr uintptr_t ModelLoaderSingletonUseSite   = 0x007FEF24;
    constexpr uintptr_t ObjectClone                   = 0x00A5D2C0;
    constexpr uintptr_t CloningProcessConstruct       = 0x004AD050;
    constexpr uintptr_t CloningProcessDestruct        = 0x004AD270;
    constexpr size_t    CloningProcessSize            = 0x1C;
    constexpr uintptr_t ObjectGetController           = 0x00A5C570;
    constexpr uintptr_t ControllerManagerRtti         = 0x011F36AC;
    constexpr uintptr_t ControllerManagerRttiUseSite  = 0x00732818;
    constexpr uintptr_t ControllerManagerSequences    = 0x38;
    constexpr uintptr_t ControllerManagerSequenceCount = 0x3E;
    constexpr uintptr_t ControllerFlags               = 0x08;
    constexpr uint16_t  ControllerActive              = 0x8;
    constexpr uintptr_t ActivateSequence              = 0x0047AAB0;
    constexpr uintptr_t DeactivateSequence            = 0x0047B220;
    constexpr uintptr_t DeactivateAllSequences        = 0x0048FEF0;
    constexpr uintptr_t StartAnimations               = 0x00A6D2D0;
    constexpr uintptr_t SequenceName                  = 0x08;
    constexpr uintptr_t SequenceLastScaledTime        = 0x3C;
    constexpr uintptr_t SequenceTextKeys              = 0x20;
    constexpr uintptr_t SequenceStartTime             = 0x4C;
    constexpr uintptr_t TextKeyCount                  = 0x0C;
    constexpr uintptr_t TextKeyArray                  = 0x10;
    constexpr size_t    TextKeySize                   = 0x08;
    constexpr uintptr_t TextKeyText                   = 0x04;
    constexpr uintptr_t DataHandlerGetSound           = 0x004616C0;
    constexpr uintptr_t NodeAttachChildSlot           = 0xDC;
    constexpr uintptr_t NodeDetachChildSlot           = 0xE8;
    constexpr uintptr_t ObjectCollision               = 0x1C;
    constexpr size_t    UpdateDataSize                = 0x0C;
    constexpr uintptr_t FadeNodeSetRange              = 0x00B4DFD0;
    constexpr uintptr_t FadeNodeTurnOff               = 0x0054B800;
    constexpr uintptr_t FadeNodeLodMultType           = 0xC4;
    constexpr uint32_t  LodMultRenderedMenu           = 8;
    constexpr uintptr_t ShadowSceneNodeAddObject      = 0x00B5EEB0;
    constexpr uintptr_t ShadowSceneNodeRemoveObject   = 0x00B5B1C0;
    constexpr uint32_t  MenuShadowSceneNode           = 1;

    /** BSFadeNode's virtual function table, to tell a model's root is one */
    constexpr uintptr_t FadeNodeVtable                = 0x010A8F90;

    /**
     * CaravanMenu::spModel, the root of the table's scene, a child of the
     * menu's shadow scene node (BSSM_SSN_MENU_OBJECT_3D, index 1, read in
     * CaravanMenu::DrawScene). CaravanMenu::PrepareGameMenu detaches the last
     * two children of spModel: nothing may be attached under it.
     */
    constexpr uintptr_t CaravanSceneRoot              = 0x011D91E4;
    constexpr uint32_t  ShadePropertyType             = 3;
    constexpr uintptr_t ShaderPropertyTextures        = 0xAC;
    constexpr uintptr_t TextureRendererData           = 0x24;
    constexpr uintptr_t TextureDataD3DTexture         = 0x64;

    /** First bytes of the functions and uses above, checked before any is used */
    constexpr uint8_t   ModelLoaderLoadFilePrologue[]     = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x88, 0xCA, 0xEE, 0x00 };
    constexpr uint8_t   ModelLoaderSingletonUse[]         = { 0x8B, 0x0D, 0x3C, 0x3B, 0x1C, 0x01 };
    constexpr uint8_t   ObjectClonePrologue[]             = { 0x53, 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x10, 0x8B, 0xF1 };
    constexpr uint8_t   CloningProcessConstructPrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x58, 0x04, 0xEF, 0x00 };
    constexpr uint8_t   CloningProcessDestructPrologue[]  = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x4D, 0xFC, 0xE8, 0x51, 0xFF, 0xFF, 0xFF };
    constexpr uint8_t   ObjectGetControllerPrologue[]     = { 0x56, 0x8B, 0x71, 0x0C, 0x57, 0x85, 0xF6, 0x74, 0x29 };
    constexpr uint8_t   ControllerManagerRttiUse[]        = { 0x68, 0xAC, 0x36, 0x1F, 0x01 };
    constexpr uint8_t   ActivateSequencePrologue[]        = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x6A, 0x00, 0x8B, 0x45, 0x1C };
    constexpr uint8_t   DeactivateSequencePrologue[]      = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x6A, 0x00, 0x51, 0xD9, 0x45, 0x0C };
    constexpr uint8_t   DeactivateAllSequencesPrologue[]  = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x89, 0x4D, 0xF4 };
    constexpr uint8_t   StartAnimationsPrologue[]         = { 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C, 0x8B, 0x77, 0x0C };
    constexpr uint8_t   DataHandlerGetSoundPrologue[]     = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D, 0xF8, 0x8B, 0x45, 0x08, 0x50 };
    constexpr uint8_t   FadeNodeSetRangePrologue[]        = { 0x51, 0xA1, 0x4C, 0x91, 0x1F, 0x01, 0x89, 0x04, 0x24 };
    constexpr uint8_t   FadeNodeTurnOffPrologue[]         = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x45, 0xFC, 0xD9, 0xEE };
    constexpr uint8_t   ShadowSceneNodeAddObjectPrologue[] = { 0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0, 0x74, 0x0E, 0xF6, 0x40, 0x30, 0x01 };
    constexpr uint8_t   ShadowSceneNodeRemoveObjectPrologue[] = { 0x56, 0x8B, 0xF1, 0x8B, 0x4C, 0x24, 0x08, 0x85, 0xC9, 0x74, 0x13 };

    /**
     * Files of the game read through its own lookup, loose or in an archive,
     * see findings/console.md §7. FileFinderGetFile: __cdecl (path, mode
     * FileReadOnly, buffer size, archive type), returns a BSFile* or null.
     * A BSFile: vtable slot 0 destroys it (__thiscall, 1 frees), slot
     * FileGetSize (__thiscall) gives its size, FileRead (__cdecl: file,
     * buffer, bytes, component sizes, component count) reads it, FilePosition
     * is moved by the caller, FileGood is set when it opened.
     */
    constexpr uintptr_t FileFinderGetFile    = 0x00AFDF20;
    constexpr uint32_t  FileReadOnly         = 0;
    constexpr uint32_t  FileBufferSize       = 0x4000;
    constexpr uint32_t  ArchiveMeshes        = 0x1;
    constexpr uint32_t  ArchiveTextures      = 0x2;
    constexpr uintptr_t FileGetSize          = 0x28;
    constexpr uintptr_t FileRead             = 0x08;
    constexpr uintptr_t FilePosition         = 0x04;
    constexpr uintptr_t FileGood             = 0x2C;
    constexpr uint8_t   FileFinderGetFilePrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x95, 0x37, 0xF2, 0x00 };

    /**
     * Menu tile internals (VrTileTextureRetry), see findings/pipboy.md §3.7.
     * Tile: vtable slot 3 (+0x0C) is GetType (__thiscall, 0x386 = image),
     * children list head at +0x04 (node: next at +0, Tile* at +8), name
     * (char*) at +0x20, flags at +0x30 (0x3FF update bits, 0x20 texture).
     * Tile::GetValue (__thiscall, trait id) returns a Value* (number at +8,
     * string at +0xC) or null when the tile has no such trait.
     * Tile::AddNeedsUpdate (__thiscall, update bits) marks the tile dirty.
     * NiAVObject::GetProperty (__thiscall, type, 3 = shade) returns the
     * image's TileShaderProperty, whose texture is at +0x60. The tile update
     * lock is a CRITICAL_SECTION.
     */
    constexpr uintptr_t TileChildren        = 0x04;
    constexpr uintptr_t TileName            = 0x20;
    constexpr uintptr_t TileFlags           = 0x30;
    constexpr uintptr_t TileGetTypeSlot     = 0x0C;
    constexpr uint32_t  TileTypeImage       = 0x386;
    constexpr uint32_t  TileUpdateTexture   = 0x20;
    constexpr uintptr_t TileGetValue        = 0x00A00F30;
    constexpr uint8_t   TileGetValuePrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x89, 0x4D, 0xF0 };
    constexpr uintptr_t TileAddNeedsUpdate  = 0x00A07530;
    constexpr uint8_t   TileAddNeedsUpdatePrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D, 0xF8,
                                                          0x81, 0x7D, 0x08, 0xFF, 0x03, 0x00, 0x00 };
    constexpr uintptr_t ObjectGetProperty   = 0x00A59D30;
    constexpr uint8_t   ObjectGetPropertyPrologue[] = { 0x53, 0x8B, 0x5C, 0x24, 0x08, 0x83, 0xFB, 0x07 };
    constexpr int32_t   PropertyTypeShade   = 3;
    constexpr uintptr_t TileShaderTexture   = 0x60;
    constexpr uintptr_t TileUpdateLock      = 0x011F3330;
    constexpr uint32_t  TraitTextureAtlas   = 0xFF9;

    /**
     * Developer mode (VrDeveloperMode), see findings/developer-mode.md.
     * SetGodMode (__cdecl, bool) is what the console's tgm calls. The data
     * handler's object list (+0x04) chains every loaded TESObject through
     * +0x20. A weapon (form type 0x28; armour is 0x18) is not playable when bit 0x80 of its
     * flags at +0x100 is set. Items are added as the console's AddItem does:
     * a TESContainer (12 bytes) built on the stack, filled with AddObject
     * (__thiscall, object, count, extra) and handed to the player with
     * AddContainerToReference (__thiscall, reference, silent).
     * GetInventoryChanges (__cdecl, reference) and GetObjectCount
     * (__thiscall, object) count an item in an inventory. A weapon's type
     * is WeaponAnimationType (0 HandToHandMelee to 13 OneHandThrown), its
     * BGSAmmoForm is at +0xA4 and its clip size a byte at +0xB0 (getter
     * 0x00525BE0). GetAmmo (BGSAmmoForm::GetAmmoHelper, __thiscall on the
     * BGSAmmoForm) returns the ammo, or an entry of the ammo list.
     */
    constexpr uintptr_t SetGodMode                 = 0x009526A0;
    constexpr uint8_t   SetGodModeCode[]           = { 0x55, 0x8B, 0xEC, 0x8A, 0x45, 0x08, 0xA2, 0xBA, 0x07, 0x1E, 0x01 };
    constexpr uintptr_t DataHandler                = 0x011C3F2C;
    constexpr uintptr_t DataHandlerObjectList      = 0x04;
    constexpr uintptr_t ObjectListRoot             = 0x04;
    constexpr uintptr_t ObjectNext                 = 0x20;
    constexpr uintptr_t FormType                   = 0x04;
    constexpr uintptr_t FormFlags                  = 0x08;
    constexpr uint32_t  FormFlagDeleted            = 0x20;
    constexpr uint8_t   FormTypeWeapon             = 0x28;
    constexpr uint8_t   FormTypeArmor              = 0x18;
    // xNVSE GameForms.h, TESObjectWEAP (32-bit), including component vtables.
    constexpr uintptr_t WeaponBaseWeight           = 0x090;
    constexpr uintptr_t WeaponBaseDamage           = 0x0A0;
    constexpr uintptr_t WeaponNumProjectiles       = 0x11E;
    constexpr uintptr_t WeaponFireRate             = 0x134;
    constexpr uintptr_t WeaponRumbleLeft           = 0x13C;
    constexpr uintptr_t WeaponRumbleRight          = 0x140;
    constexpr uintptr_t WeaponRumbleDuration       = 0x144;
    constexpr uintptr_t WeaponFlags                = 0x100;
    constexpr uint8_t   WeaponFlagNotPlayable      = 0x80;
    /// TESObjectWEAP::IsAutomaticWeapon (0x00524B40) tests this bit of the
    /// same flags, see findings/melee.md §11
    constexpr uint8_t   WeaponFlagAutomatic        = 0x02;
    constexpr size_t    ContainerSize              = 0x0C;
    constexpr uintptr_t ContainerConstruct         = 0x00481610;
    constexpr uintptr_t ContainerDestruct          = 0x00481680;
    constexpr uint8_t   ContainerConstructPrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x1B, 0x8F, 0xF0, 0x00, 0x64, 0xA1 };
    constexpr uintptr_t ContainerAddObject         = 0x004818E0;
    constexpr uint8_t   ContainerAddObjectPrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0xB6, 0x77, 0xF1, 0x00, 0x64, 0xA1 };
    constexpr uintptr_t ContainerAddToReference    = 0x004821A0;
    constexpr uint8_t   ContainerAddToReferencePrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x79, 0xEF, 0xEE, 0x00, 0x64, 0xA1 };
    constexpr uintptr_t GetInventoryChanges        = 0x004BF220;
    constexpr uint8_t   GetInventoryChangesPrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x13, 0x12, 0xEF, 0x00, 0x64, 0xA1 };
    constexpr uintptr_t InventoryObjectCount       = 0x004C8F30;
    constexpr uint8_t   InventoryObjectCountPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14, 0x89, 0x4D, 0xF0, 0xC7, 0x45, 0xF4 };
    constexpr uint8_t   FormTypeAmmo               = 0x29;
    constexpr uintptr_t WeaponAmmoForm             = 0xA4;
    constexpr uintptr_t WeaponClipRounds           = 0xB0;
    constexpr uintptr_t AmmoFormGetAmmo            = 0x00474920;
    constexpr uint8_t   AmmoFormGetAmmoPrologue[]  = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14, 0x89, 0x4D, 0xEC,
                                                     0xC7, 0x45, 0xFC, 0x00, 0x00, 0x00, 0x00 };

    /**
     * Melee hits, see findings/melee.md §8. Actor::CombatHit(target, power,
     * projectile, meleeEffect) is __thiscall with four stack arguments,
     * the bytes read as bytes (ret 0x10); Actor::MeleeAttack calls it with
     * no projectile when the swing animation reaches its Hit key. Checked
     * by its prologue (SEH frame with handler 0x00F14D56).
     */
    constexpr uintptr_t CombatHit = 0x00899CB0;
    constexpr uint8_t   CombatHitPrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x56, 0x4D, 0xF1, 0x00,
                                                0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };

    /**
     * Actor::MeleeAttack(power, inCombat), __thiscall, two byte arguments
     * (ret 8). Actor::HandlePostAnimationActions calls it at this site for
     * the player when the swing animation reaches its Hit key, see
     * findings/melee.md §11.
     */
    constexpr uintptr_t MeleeAttack         = 0x00899200;
    constexpr uintptr_t MeleeAttackCallSite = 0x008BAEFE;

    /**
     * ReferenceProcessLists (0x011E0E80, as CombatUtilities::GetFacingTarget
     * reads it): its process array at +4 starts with a NiTArray of actors
     * (data pointer at +4) and holds the end index of each process level at
     * +0x20 + level * 4. High-process actors come first, up to the end of
     * level 0. The player is not in it.
     */
    constexpr uintptr_t ProcessActors      = 0x011E0E88;
    constexpr uintptr_t ProcessHighEnd     = 0x011E0EA4;

    /**
     * TESObjectREFR::IsActor vtable slot, __thiscall without arguments,
     * returns a bool (called by GetFacingTarget on each process entry).
     */
    constexpr uintptr_t RefIsActorSlot     = 0x100;

    /**
     * Actor::IsDead(bool), vtable slot, __thiscall, ret 4, returns a bool
     * (called on the target by HitData::CheckCriticalStrike, Steam
     * 0x009B7060, with 0).
     */
    constexpr uintptr_t ActorIsDeadSlot    = 0x22C;

    /**
     * Hit limb, see findings/melee.md §10. HitData::SetTargetedLimb
     * (Projectile*), __thiscall, ret 4, picks the limb of a melee hit along
     * the attacker's view; the non-projectile HitData::InitializeHitData
     * calls it once, after the damage, critical and armour are computed.
     * The callees it uses are checked by their calls inside it.
     */
    constexpr uintptr_t SetTargetedLimb         = 0x009B6620;
    constexpr uintptr_t SetTargetedLimbCallSite = 0x009B562D;

    /// Actor::GetActorBase, __thiscall without arguments
    constexpr uintptr_t ActorGetBase            = 0x004181E0;
    constexpr uintptr_t ActorGetBaseCallSite    = 0x009B6693;
    /// TESActorBase::GetBodyPartData, virtual, __thiscall without arguments
    constexpr uintptr_t ActorBaseBodyPartDataSlot = 0x180;
    /// Actor::GetDamageLocation(NiNode*), __thiscall, ret 4: the limb of a
    /// bone (walking up its parents), 14 for the weapon or -1
    constexpr uintptr_t ActorGetDamageLocation  = 0x008B3EF0;
    constexpr uintptr_t ActorGetDamageLocationCallSite = 0x009B6AA9;
    /// BaseProcess::GetDamageNode(LIMB_ENUM), virtual, __thiscall, ret 4
    constexpr uintptr_t ProcessDamageNodeSlot   = 0x6D0;
    /// BGSBodyPartData::GetBodyPart(LIMB_ENUM), __thiscall, ret 4
    constexpr uintptr_t BodyPartDataGetPart     = 0x005E50F0;
    constexpr uintptr_t BodyPartDataGetPartCallSite = 0x009B6AFB;
    /// BGSBodyPart::GetPartType, __thiscall without arguments
    constexpr uintptr_t BodyPartGetType         = 0x005E5300;
    constexpr uintptr_t BodyPartGetTypeCallSite = 0x009B6ED7;
    /// CombatFormulas::CalcTargetedLimbDamage(ActorValueOwner*, BGSBodyPart*,
    /// float), __cdecl, float in ST0
    constexpr uintptr_t CalcTargetedLimbDamage  = 0x00647A30;
    constexpr uintptr_t CalcTargetedLimbDamageCallSite = 0x009B6F42;
    /// TESObjectWEAP::GetLimbDamageMult, __thiscall without arguments, float in ST0
    constexpr uintptr_t WeaponGetLimbDamageMult = 0x009B7040;
    constexpr uintptr_t WeaponGetLimbDamageMultCallSite = 0x009B6FC5;
    /// HitData::SetBonusMult(float), __thiscall, ret 4: keeps the largest
    constexpr uintptr_t HitDataSetBonusMult     = 0x009B7840;
    constexpr uintptr_t HitDataSetBonusMultCallSite = 0x009B6FE3;

    /// Actor's ActorValueOwner base
    constexpr uintptr_t ActorValueOwnerBase     = 0xA4;
    /// ActorValueOwner vtable slots, __thiscall, ret 4, float in ST0: the
    /// base value (called with Health by CalcTargetedLimbDamage) and the
    /// current one, next but one in the same table (IDA)
    constexpr uintptr_t AvOwnerBaseFloatSlot    = 0x04;
    constexpr uintptr_t AvOwnerFloatSlot        = 0x0C;
    /// ActorValue::Index of Health
    constexpr uint32_t  AvHealth                = 16;

    /// HitData fields
    constexpr uintptr_t HitAggressor            = 0x00;
    constexpr uintptr_t HitTarget               = 0x04;
    constexpr uintptr_t HitProjectile           = 0x08;
    constexpr uintptr_t HitDamageLimb           = 0x10;
    constexpr uintptr_t HitHealthDamage         = 0x14;
    constexpr uintptr_t HitLimbDamage           = 0x20;
    constexpr uintptr_t HitWeapon               = 0x30;
    constexpr uintptr_t HitLocation             = 0x38;
    constexpr uintptr_t HitDirection            = 0x44;
    constexpr uintptr_t HitVatsCommand          = 0x54;
    constexpr uintptr_t HitFlags                = 0x58;

    /// HitData::Flag bits, set by HitData::CheckCriticalStrike (Steam 0x009B7060)
    constexpr uint32_t  HitFlagCritical         = 0x004;
    constexpr uint32_t  HitFlagSneakAttack      = 0x400;

    /// BGSBodyPart::LIMB_ENUM: torso 0 to brain 13, then the weapon
    constexpr int32_t   LimbWeapon              = 14;

    /**
     * Charged (power) attacks, see findings/melee.md §12.
     * PlayerCharacter::CheckUserInputAttacks adds the frame time (the
     * application timer's step after the time multiplier, BSTimer::fDelta at
     * +0x0C, BSTimer::GetSeconds 0x0084D030) to its power timer each frame
     * the attack control stays held after the press, and makes the attack a
     * power attack once the timer exceeds fPowerAttackDelay (Setting, value
     * at SettingValue). Not while overencumbered (PlayerCharacter vtable
     * slot below, __thiscall, returns a bool) nor while swimming
     * (Actor::IsSwimming, __thiscall, returns a bool), called from the
     * site below.
     */
    constexpr uintptr_t PowerAttackDelay        = 0x011CDDA8;
    constexpr uintptr_t TimerDelta              = 0x0C;
    constexpr uintptr_t PlayerOverEncumberedSlot = 0x358;
    constexpr uintptr_t ActorIsSwimming         = 0x005A2030;
    constexpr uintptr_t ActorIsSwimmingCallSite = 0x009495FD;

    /**
     * Action points of a power attack, see findings/melee.md §12.2.
     * PlayerCharacter::DamageActionPoints(float) (__thiscall, ret 4) takes
     * action points away, none in god mode or while a save loads.
     * PlayerCharacter::IsGodMode (__cdecl, returns a bool): tgm or the
     * demigod setting. The weapon's weight is what the inventory counts
     * (InventoryChanges::GetInventoryWeight, calls below):
     * TESObjectWEAP::GetWeight(bool modded) (__thiscall, ret 4, float in
     * ST0) with ItemChange::HasModEffectActive(effect) (__thiscall, ret 4,
     * returns a bool) for the weight mod (effect 4), then Pack Rat: if
     * BGSEntryPoint::HandleEntryPoint (__cdecl, entry point, perk owner,
     * float* result) gives Modify Light Items (0x37) a value above 0, an
     * item no heavier than fPackRatThreshold weighs fPackRatModifier times
     * its weight.
     */
    constexpr uintptr_t PlayerDamageActionPoints = 0x0093AB80;
    constexpr uint8_t   PlayerDamageActionPointsPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0xE8, 0x24, 0x7B, 0x01, 0x00 };
    constexpr uintptr_t PlayerIsGodMode         = 0x009526B0;
    constexpr uint8_t   PlayerIsGodModePrologue[] = { 0x55, 0x8B, 0xEC, 0xB9, 0x94, 0x08, 0x1E, 0x01, 0xE8, 0xA3, 0x66, 0xAB };
    constexpr uintptr_t WeaponGetWeight         = 0x004BE380;
    constexpr uintptr_t WeaponGetWeightCallSite = 0x004D0A43;
    constexpr uintptr_t ItemHasModEffect        = 0x004BDA70;
    constexpr uintptr_t ItemHasModEffectCallSite = 0x004D0A37;
    constexpr uint32_t  WeaponModDecreaseWeight = 4;
    constexpr uintptr_t HandleEntryPoint        = 0x005E58F0;
    constexpr uintptr_t HandleEntryPointCallSite = 0x004D094C;
    constexpr uint32_t  EntryPointModifyLightItems = 0x37;
    constexpr uintptr_t PackRatModifier         = 0x011C64A8;
    constexpr uintptr_t PackRatThreshold        = 0x011C6478;
    /// ActorValue::Index of ActionPoints
    constexpr uint32_t  AvActionPoints          = 12;

    /**
     * Manual reload, see findings/reload.md. Every reload of the player goes
     * through PlayerCharacter::ReloadWeaponNV, reached through this entry
     * of the PlayerCharacter vtable: __thiscall with the weapon, the reload
     * animation (0 none, 1 queued, 2 played at once), whether the extended
     * magazine counts and whether a looping weapon loads the whole
     * inventory (both bools on the stack), ret 0x10, returns a bool in AL.
     * Its callers are told apart by their return address: the reload
     * control (CheckUserInputAttacks) and the automatic reload when a shot
     * empties the clip (Actor::UseAmmo).
     */
    constexpr uintptr_t PlayerReloadWeaponSlot = 0x0108AE28;
    constexpr uintptr_t PlayerReloadWeapon     = 0x0095D3F0;
    constexpr uintptr_t ReloadReturnControl    = 0x00949803;
    constexpr uintptr_t ReloadReturnEmptyClip  = 0x008A8C31;

    /**
     * The clip: the process's virtual GetCurrentAmmo (MiddleHighProcess
     * 0x005F7590 reads +0x118) returns an inventory entry whose count is
     * the rounds in the clip.
     */
    constexpr uintptr_t ProcessCurrentAmmoSlot = 0x14C;
    constexpr uintptr_t InventoryEntryCount    = 0x04;

    /**
     * Jams: when Actor::StartAttack rolls a jam it looks up the jam
     * animation group with Actor::GetAnimGroup (__thiscall with the group,
     * the weapon entry, a hand-to-hand check and the animation, ret 0x10,
     * returns the 16-bit group) at this call, and starts neither the jam
     * nor the attack if the group returned is not the jam group.
     */
    constexpr uintptr_t JamAnimGroupCallSite   = 0x00894040;
    constexpr uintptr_t ActorGetAnimGroup      = 0x00897910;

    /**
     * Before it rolls a jam, Actor::StartAttack reads the clip's count
     * with the inventory entry's GetCount (__thiscall, returns [ecx+4]) at
     * these two calls: with fewer rounds than a shot uses and none at all,
     * the attack does not start and the player hears the weapon's attack
     * fail sound (the dry click) when the attack control was just pressed.
     * See findings/reload.md §5.2.
     */
    constexpr uintptr_t StartAttackClipCallSite    = 0x00893B88;
    constexpr uintptr_t StartAttackClipEmptyCallSite = 0x00893C24;
    constexpr uintptr_t InventoryEntryGetCount     = 0x00726070;

    /**
     * Weapon form: its attack fail sound (TESSound*,
     * TESObjectWEAP::GetAttackFailSound 0x005224C0)
     */
    constexpr uintptr_t WeaponAttackFailSound      = 0x22C;

    /**
     * The message V.A.T.S. shows when the player has too little ammunition,
     * see findings/reload.md §4.1. VATSMenu::DoIdle reads the
     * sVATSMessageNoAmmo game setting (string value at SettingValue, "You
     * don't have enough ammo." in English) at the checked site and hands it
     * to HUDMainMenu::ShowMessage with the sad face (2), no image, no sound,
     * 2 s and not instant. Interface::ShowMessage (__cdecl, same arguments)
     * does the same once the HUD exists.
     */
    constexpr uintptr_t NoAmmoMessageSetting   = 0x011D28C8;
    constexpr uintptr_t NoAmmoMessageReadSite  = 0x007EE86C;
    constexpr uint8_t   NoAmmoMessageRead[] = {
      0xB9, 0xC8, 0x28, 0x1D, 0x01, 0xE8, 0x7A, 0x55, 0xC1, 0xFF,
      0x50, 0x8B, 0x0D, 0xC0, 0x96, 0x1D, 0x01, 0xE8, 0xFE, 0x6A, 0xF8, 0xFF,
    };
    constexpr uintptr_t ShowHudMessage         = 0x007052F0;
    constexpr uint8_t   ShowHudMessagePrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x38, 0xC3, 0xEE, 0x00 };
    constexpr uint32_t  HudMessageSad          = 2;

    /**
     * What V.A.T.S. shows by its action point meter when the player has
     * too few of them, see findings/melee.md §12.5: the sActionPointsShort
     * label ("AP") and the sVATSMessageLowAP text beside it, both read by
     * VATSMenu::Create at the checked sites (string value at SettingValue).
     * The inventory plays UIVATSInsufficientAP when action points or a
     * hotkey are refused.
     */
    constexpr uintptr_t ActionPointsShortSetting  = 0x011D3E8C;
    constexpr uintptr_t ActionPointsShortReadSite = 0x007EA40A;
    constexpr uint8_t   ActionPointsShortRead[]   = { 0xB9, 0x8C, 0x3E, 0x1D, 0x01, 0xE8, 0xDC, 0x99, 0xC1, 0xFF };
    constexpr uintptr_t LowApMessageSetting       = 0x011D1D90;
    constexpr uintptr_t LowApMessageReadSite      = 0x007EA497;
    constexpr uint8_t   LowApMessageRead[]        = { 0xB9, 0x90, 0x1D, 0x1D, 0x01, 0xE8, 0x4F, 0x99, 0xC1, 0xFF };

    /**
     * Weapon form: the data of its name (TESFullName at +0x30) and of its
     * model's path (TESModel at +0x3C). Its clip size is WeaponClipRounds.
     */
    constexpr uintptr_t WeaponFullName         = 0x34;
    constexpr uintptr_t WeaponModelPath        = 0x40;

    /**
     * Whether the weapon reloads one round at a time (TESObjectWEAP::
     * GetIsLoopingReload 0x004938C0 reads this byte).
     */
    constexpr uintptr_t WeaponLoopingReload    = 0x384;

    /**
     * The reload callers ask ItemHasModEffect (above) for the extended
     * magazine's effect on the weapon's inventory entry. ReloadWeapon
     * counts the rounds it can put in the clip with InventoryObjectCount
     * (above) on GetInventoryChanges.
     */
    constexpr uint32_t  ModEffectClipSize      = 2;

    /**
     * The weapon's reload animation, read without playing it, see
     * findings/reload.md §8.2 (GOG database, bytes checked in Ghidra).
     *
     * TESObjectWEAP::GetReloadAnim, __thiscall with the extended magazine
     * bool, ret 4, returns the group (0xB1 + the weapon's reload
     * animation). Actor::GetAnimGroup (above) turns it into the full
     * 16-bit group of an AnimData, whose low byte is that group if the
     * AnimData has it. The AnimData's sequences are a NiTPointerMap from
     * the full group to an AnimSequenceBase, whose GetAt is __thiscall with
     * the group and the result's address, ret 8, returns a bool in AL; the
     * AnimSequenceBase's virtual GetSequenceToPlay (__thiscall with an
     * index, 0 being the first) returns the BSAnimGroupSequence, which is a
     * NiControllerSequence with its TESAnimGroup at +0x74.
     */
    constexpr uintptr_t WeaponGetReloadAnim        = 0x0051E2A0;
    constexpr uintptr_t AnimDataSequences          = 0xDC;
    constexpr uintptr_t AnimDataReloadSpeed        = 0x118;
    constexpr uintptr_t AnimSequenceMapGetAt       = 0x0049C390;
    constexpr uintptr_t AnimSequenceToPlaySlot     = 0x10;
    constexpr uintptr_t AnimSequenceGroup          = 0x74;

    /**
     * NiControllerSequence: an array of tracks (InterpArrayItem, 0x10
     * bytes, its interpolator first) and one of the same size naming
     * their targets (IDTag, 0x14 bytes, the object's name first), and the
     * time range of its keys (GetInterpolatorAt 0x004937A0, GetIDTag
     * 0x007E4FC0, GetBeginKeyTime 0x00759450, GetEndKeyTime 0x00508100).
     * A NiInterpolator's virtual UpdateTransform (__thiscall with the time,
     * the target and a NiQuatTransform to fill, returns a bool in AL) gives
     * the track's translation, rotation (NiQuaternion w, x, y, z) and scale
     * at a time, each -FLT_MAX where the track has none
     * (NiBSplineCompTransformInterpolator 0x00A50F60 at +0x8C of its
     * vtable). IsTransformValueSupported says whether it has one.
     */
    constexpr uintptr_t SequenceArraySize          = 0x0C;
    constexpr uintptr_t SequenceInterpolators      = 0x14;
    constexpr uintptr_t SequenceInterpolatorSize   = 0x10;
    constexpr uintptr_t SequenceIdTags             = 0x18;
    constexpr uintptr_t SequenceIdTagSize          = 0x14;
    constexpr uintptr_t SequenceBeginKeyTime       = 0x2C;
    constexpr uintptr_t SequenceEndKeyTime         = 0x30;
    constexpr uintptr_t InterpolatorUpdateTransformSlot = 0x8C;
    constexpr uintptr_t InterpolatorIsTransformSlot     = 0xB8;

    /**
     * A track's IDTag also names the controller type (+0x08), a NiFixedString
     * like the object's name. A NiInterpolator's virtual UpdateFloat
     * (__thiscall with the time, the target and a float to fill, returns a
     * bool in AL) and IsFloatValueSupported read a float track, such as a
     * particle emitter's birth rate (NiInterpolator_vtbl, GOG database).
     */
    constexpr uintptr_t SequenceIdTagControllerType = 0x08;
    constexpr uintptr_t InterpolatorUpdateFloatSlot = 0x9C;
    constexpr uintptr_t InterpolatorIsFloatSlot     = 0xA8;

    /**
     * Particles, see findings/throw.md §7 (GOG database): a NiObjectNET's
     * controllers are a list (NiTimeController, next at +0x30, target at
     * +0x2C). A NiPSysEmitterCtlr (vtable below) emits the particles of its
     * target NiParticleSystem through its emitter (+0x3C) while an
     * animation drives its birth rate; without the animation it emits
     * nothing. NiPSysEmitterCtlr::EmitParticles (__thiscall, ret 0x18:
     * update time, current and last times, emission start and stop times,
     * birth rate per second) emits floor((min(current, stop) - start) *
     * rate) - floor((last - start) * rate) particles, aged from the start,
     * where the emitter object puts them. NiUpdateData starts with its time.
     */
    constexpr uintptr_t ObjectControllers           = 0x0C;
    constexpr uintptr_t ControllerTarget            = 0x2C;
    constexpr uintptr_t ControllerNext              = 0x30;
    constexpr uintptr_t PSysEmitterCtlrVtable       = 0x010BD594;
    constexpr uintptr_t PSysEmitterCtlrEmit         = 0x00C1C3C0;
    constexpr uint8_t   PSysEmitterCtlrEmitPrologue[] = { 0x51, 0xD9, 0xEE, 0x8B, 0xD1, 0xD9, 0x44, 0x24, 0x1C, 0x89, 0x14, 0x24 };

    /**
     * What becomes of the particles given (GOG database, read by the fuse
     * sparks' diagnostic). NiPSysData::AddParticle (0x00C24EA0) only counts
     * a particle as added; NiParticleSystem::Do_UpdateSystem (0x00C1B260),
     * run by the system's NiPSysUpdateCtlr (vtable below, Update
     * 0x00C271C0) while that controller is active (flags bit 0x8,
     * NiTimeController::DontDoUpdate), makes the added ones active, runs
     * the modifiers and stores its time. NiGeometry +0xB8 model data;
     * NiPSysData +0x08 particles at most (u16), +0x10 bound (radius at
     * +0x1C), +0x50 active (u16), +0x78 added (u16); NiParticleSystem
     * +0xD4 last update time (-FLT_MAX before the first); the controller's
     * flags are ControllerFlags (ControllerActive); NiPSysEmitter +0x48
     * particle lifespan. Do_UpdateSystem is the virtual UpdateSystem(float
     * time) at +0xF0 of NiParticleSystem, NiMeshParticleSystem and
     * BSStripParticleSystem (vtables 0x010BD450, 0x010BDD88, 0x010BE360);
     * the update controller calls it there with its scaled time. The
     * first-person model is updated with a NiUpdateData of time 0 without
     * its controllers (PlaceCamera, 0x00874DD4).
     */
    constexpr uintptr_t GeometryModelData           = 0xB8;
    constexpr uintptr_t PSysDataMaxParticles        = 0x08;
    constexpr uintptr_t PSysDataBoundRadius         = 0x1C;
    constexpr uintptr_t PSysDataActiveParticles     = 0x50;
    constexpr uintptr_t PSysDataAddedParticles      = 0x78;
    constexpr uintptr_t PSysLastUpdateTime          = 0xD4;
    constexpr uintptr_t PSysUpdateCtlrVtable        = 0x010BE6B4;
    constexpr uintptr_t PSysEmitterCtlrEmitter      = 0x3C;
    constexpr uintptr_t PSysEmitterLifeSpan         = 0x48;
    constexpr uintptr_t PSysUpdateSystemSlot        = 0xF0;

    /**
     * TESAnimGroup: the sounds of the animation's "Sound:" text keys,
     * read when it is loaded (GetSound 0x005F3710): their count and an
     * array of AnimGroupSound (0x10 bytes: the time, the volume as a byte
     * out of 255, the pitch, the TESSound).
     */
    constexpr uintptr_t AnimGroupSoundCount        = 0x34;
    constexpr uintptr_t AnimGroupSounds            = 0x38;
    constexpr uintptr_t AnimGroupSoundSize         = 0x10;
    constexpr uintptr_t AnimGroupSoundVolume       = 0x04;
    constexpr uintptr_t AnimGroupSoundPitch        = 0x08;
    constexpr uintptr_t AnimGroupSoundForm         = 0x0C;

    /**
     * How TESAnimGroup::PlaySounds (0x005F2B60) plays them for the player
     * in first person: BSAudio::GetSoundHandleByFilename (__thiscall on the
     * BSAudio singleton with the handle to fill, the sound's file name
     * (TESSound::GetFilename, __thiscall), the flags and the TESSound, ret
     * 0x10), then on the 12-byte BSSoundHandle SetPosition (three floats),
     * SetVolume, SetModFrequency (the pitch times the reload speed) and
     * Play (whether it loops). The flags are the TESSound's loop flag
     * (ConvertLoopFlag, __cdecl, of its flags at +0x48), 2D if its flag
     * 0x40 is set and 3D otherwise, one shot, first person, ignoring the
     * time scale and driven by an animation. Sounds played with no
     * reference (interface animations) are system sounds
     * (BSAnimGroupSequence::PlaySounds, 0x004EF7D1). Sounds driven by an
     * animation are paused while a menu is open
     * (InterfaceManager::PreIdleStuff calls BSAudio::PauseAnimationSounds,
     * 0x0070BBA0); the interface's own sounds are 2D, system and one shot
     * only (InterfaceManager::PlayMenuSound, 0x00717280). A looping sound
     * plays until BSSoundHandle::Stop (__thiscall, no argument, GOG
     * database) is called on a handle holding its ID.
     */
    constexpr uintptr_t AudioSingleton             = 0x011F6D98;
    constexpr uintptr_t AudioGetSoundByFilename    = 0x00AD7480;
    constexpr uintptr_t SoundGetFilename           = 0x00511840;
    constexpr uintptr_t SoundConvertLoopFlag       = 0x005E39B0;
    constexpr uintptr_t SoundHandleSetPosition     = 0x00AD8B60;
    constexpr uintptr_t SoundHandleSetVolume       = 0x00AD89E0;
    constexpr uintptr_t SoundHandleSetFrequency    = 0x00AD8A90;
    constexpr uintptr_t SoundHandlePlay            = 0x00AD8830;
    constexpr uintptr_t SoundHandleStop            = 0x00AD88F0;
    constexpr uintptr_t SoundFormFlags             = 0x48;
    constexpr uint32_t  SoundForm2D                = 0x40;
    constexpr uint32_t  SoundFlag2D                = 0x1;
    constexpr uint32_t  SoundFlag3D                = 0x2;
    constexpr uint32_t  SoundFlagSystem            = 0x20;
    constexpr uint32_t  SoundFlagOneShot           = 0x100;
    constexpr uint32_t  SoundFlagFirstPerson       = 0x40000;
    constexpr uint32_t  SoundFlagIgnoreTimescale   = 0x200000;
    constexpr uint32_t  SoundFlagAnimationDriven   = 0x40000000;

    /**
     * The V.A.T.S. highlight, reproduced for the weapon parts to work, see
     * findings/reload.md §9.1. DrawWorld_ImageSpace (0x00875FD0) calls
     * BSShaderManager::RenderImageSpaceEffects (__cdecl: renderer, target,
     * destination) at ImageSpaceEffectsCallSite. V.A.T.S. keeps its mask in
     * the NiPointer at VatsMaskTexture while it draws one.
     *
     * The mask, a rendered texture of type TEX_INTERFACE_VATS, is borrowed
     * from and returned to the texture manager (GetTextureManager, __cdecl;
     * BorrowRenderedTexture, __thiscall: renderer, type, three zeros;
     * ReturnRenderedTexture, __thiscall: the texture). It is drawn into
     * between StartOffscreen (__cdecl: clear flags, the texture's group from
     * GetGroup, __thiscall) and StopOffscreen (__cdecl), with the renderer's
     * background colour cleared (vtable slots, __thiscall with a NiColorA*),
     * colour writes off for the depth pass (SetColorWriteEnable, __cdecl:
     * mask, 1; RestoreColorWriteEnable, __cdecl: 1), both lighting shaders
     * writing alpha, and the V.A.T.S. manager's accumulator and the shader
     * manager in the constant alpha render mode (__thiscall and __cdecl).
     * The nodes go through the world scene graph's culling process
     * (WorldSceneGraph and SceneGraphCuller above; SetAccumulator,
     * SetCullMode, __thiscall) into AccumulateScene (__cdecl: camera, node,
     * culler) and RenderScene (__cdecl: camera, accumulator, 0).
     *
     * The manager (Interface::GetVATSEffect, __cdecl) sets the interface
     * image space effect up from the mask in PrepareHighlightEffect
     * (__thiscall: 0, mask, 0, 0; ret 0x10), from its own distortion,
     * pulse and burst; ShutdownEffect (__cdecl) turns it off again. The
     * effect's statics the fork sets afterwards are below, and the
     * settings' values are at SettingValue. The texture manager's calls are
     * the interface texture's, above.
     */
    constexpr uintptr_t ImageSpaceEffectsCallSite  = 0x00876136;
    constexpr uintptr_t RenderImageSpaceEffects    = 0x00B55AC0;
    constexpr uintptr_t VatsMaskTexture            = 0x011DEB38;
    constexpr uintptr_t GetVatsEffect              = 0x00705910;
    constexpr uintptr_t VatsPrepareHighlight       = 0x00801BB0;
    constexpr uintptr_t VatsShutdownEffect         = 0x008019D0;
    constexpr uintptr_t VatsEffectAccumulator      = 0x2CC;
    constexpr uint32_t  TextureInterfaceVats       = 0x2F;
    constexpr uintptr_t RenderedTextureGetGroup    = 0x00B6B260;
    constexpr uintptr_t StartOffscreen             = 0x00B6B8D0;
    constexpr uintptr_t StopOffscreen              = 0x00B6B790;
    constexpr uint32_t  ClearAll                   = 7;
    constexpr uintptr_t RendererGetBackgroundSlot  = 0xB4;
    constexpr uintptr_t RendererSetBackgroundSlot  = 0xAC;
    constexpr uintptr_t SetColorWriteEnable        = 0x00B98380;
    constexpr uintptr_t RestoreColorWriteEnable    = 0x004ECED0;
    constexpr uintptr_t Lighting30AlwaysWriteAlpha = 0x01200BF6;
    constexpr uintptr_t ShadowLightAlwaysWriteAlpha = 0x011FD86C;
    constexpr uintptr_t AccumulatorSetRenderMode   = 0x004A1040;
    constexpr uintptr_t ShaderManagerSetRenderMode = 0x00B4F450;
    constexpr uint32_t  RenderModeNormal           = 0;
    constexpr uint32_t  RenderModeConstAlpha       = 8;
    constexpr uintptr_t CullingSetAccumulator      = 0x004A0FD0;
    constexpr uintptr_t CullingSetCullMode         = 0x004FB0B0;
    constexpr uint32_t  CullModeNormal             = 0;
    constexpr uint32_t  CullModeAllPass            = 1;
    constexpr uintptr_t AccumulateScene            = 0x00B6BEE0;
    constexpr uintptr_t RenderScene                = 0x00B6C0D0;
    constexpr uintptr_t InterfaceBlurIntensity     = 0x011AE5EC;
    constexpr uintptr_t InterfaceBlurRadius        = 0x011AE5E8;
    constexpr uintptr_t InterfacePulse             = 0x011AE5FC;
    constexpr uintptr_t InterfaceDistortVertical   = 0x012007F0;
    constexpr uintptr_t InterfaceDistortHorizontal = 0x011AE5F8;
    constexpr uintptr_t InterfaceDistortPosition   = 0x012007F4;
    constexpr uintptr_t SettingBlurIntensityVats   = 0x011DB714;
    constexpr uintptr_t SettingBlurRadiusVats      = 0x011DB720;
    constexpr uintptr_t SettingTargetPulseRateVats = 0x011DB78C;

    /**
     * BSShaderManager::pCamera, which DrawWorld_ImageSpace sets to the world
     * camera just before the redirected call (mov [0x011F917C], eax at
     * 0x00876125, Ghidra) and RenderScene to the camera it draws with.
     */
    constexpr uintptr_t ShaderManagerCamera        = 0x011F917C;

    /**
     * First bytes of the functions above, compared between the GOG database
     * and the Steam executable (2026-10-18) and checked before any is
     * called: PrepareHighlightEffect, ShutdownEffect, AccumulateScene and
     * RenderScene (BorrowRenderedTexture's is above).
     */
    constexpr uint8_t VatsPrepareHighlightPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14, 0x89, 0x4D, 0xEC, 0x51, 0xD9, 0xEE };
    constexpr uint8_t VatsShutdownEffectPrologue[]   = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x89, 0x4D, 0xFC, 0x6A, 0x00, 0x6A };
    constexpr uint8_t AccumulateScenePrologue[]      = { 0x6A, 0xFF, 0x68, 0x18, 0xAD, 0xF2, 0x00, 0x64, 0xA1, 0x00, 0x00, 0x00 };
    constexpr uint8_t RenderScenePrologue[]          = { 0x8B, 0x0D, 0x48, 0x47, 0x1F, 0x01, 0x56, 0x8B, 0x74, 0x24, 0x0C, 0x85 };

    /**
     * Holsters, see findings/quick-menu.md §5. Actor::PlayPickUpSound
     * (__thiscall: item form, pick up, use; ret 0xC) plays the item's pick
     * up or put down sound, in 2D for the player. Actor::GetAnimAction
     * (__thiscall, no argument) returns the player's anim action, -1 when
     * none.
     */
    constexpr uintptr_t PlayPickUpSound            = 0x008ADED0;
    constexpr uint8_t   PlayPickUpSoundPrologue[]  = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x68, 0x51, 0xF1, 0x00, 0x64, 0xA1 };
    constexpr uintptr_t ActorGetAnimAction         = 0x008A7570;
    constexpr uint8_t   ActorGetAnimActionPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x45, 0xFC, 0x83, 0x78 };

    /**
     * Hotkeys, see findings/quick-menu.md §1-3. Eight slots, the second of
     * which is the ammunition swap, not a hotkey.
     *
     * - InventoryChanges::GetHotKeyItem (__thiscall, slot, ret 4) returns a
     *   new inventory entry, freed with the entry's deleting destructor
     *   (__thiscall, flags 1).
     * - An entry's name (__thiscall, no argument), icon path relative to
     *   Data\Textures (__thiscall, reference 0, ret 4), whether it is worn
     *   (__thiscall, 0, ret 4, bool) and its weapon's hotkey slot
     *   (__thiscall, -1 if none).
     * - The HUD's hotkey wheel (HUDMainMenu+0x1C8) and the inventory's
     *   (InventoryMenu+0xE8): Select (__thiscall, slot, ret 4) picks a slot,
     *   Use (__thiscall) equips or unequips its item as the gamepad's D-pad
     *   does, Visible (__thiscall, bool) tells whether the wheel is shown.
     */
    constexpr uint32_t  HotKeySlotCount            = 8;
    constexpr uint32_t  HotKeyAmmoSwapSlot         = 1;
    constexpr uintptr_t GetHotKeyItem              = 0x004BF4B0;
    constexpr uint8_t   GetHotKeyItemPrologue[]    = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x38, 0x12, 0xEF, 0x00, 0x64, 0xA1 };
    constexpr uintptr_t InventoryEntryDelete       = 0x004459E0;
    constexpr uint8_t   InventoryEntryDeletePrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x4D, 0xFC, 0xE8, 0x01 };
    constexpr uintptr_t InventoryEntryName         = 0x004BE2D0;
    constexpr uint8_t   InventoryEntryNamePrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D, 0xF8, 0x6A, 0x00, 0x68 };
    constexpr uintptr_t InventoryEntryIcon         = 0x004BE200;
    constexpr uint8_t   InventoryEntryIconPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14, 0x89, 0x4D, 0xEC, 0xC7, 0x45, 0xFC };
    constexpr uintptr_t InventoryEntryWorn         = 0x004BDDD0;
    constexpr uint8_t   InventoryEntryWornPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x89, 0x4D, 0xF4, 0x8B, 0x45, 0xF4 };
    constexpr uintptr_t InventoryEntryHotKey       = 0x004BD7A0;
    constexpr uint8_t   InventoryEntryHotKeyPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x89, 0x4D, 0xF4, 0xC7, 0x45, 0xFC };
    constexpr uintptr_t HotKeyWheelSelect          = 0x00701E00;
    constexpr uint8_t   HotKeyWheelSelectPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D, 0xFC, 0x8B, 0x45, 0x08 };
    constexpr uintptr_t HotKeyWheelUse             = 0x00701E80;
    constexpr uint8_t   HotKeyWheelUsePrologue[]   = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x38, 0x56, 0x89, 0x4D, 0xE4, 0xA1, 0x3C };
    constexpr uintptr_t HotKeyWheelVisible         = 0x00701740;
    constexpr uint8_t   HotKeyWheelVisiblePrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x68, 0xA3, 0x0F, 0x00, 0x00 };
    constexpr uintptr_t HudHotKeyWheel             = 0x1C8;

    /**
     * HUDMainMenu::UpdateHotkeysWheel (0x0077DA60) reads the D-pad in
     * gamepad mode through HotKeyWheel::HandleHotkeyInput(-1) (__thiscall,
     * slot, ret 4): a direction held arms the wheel, its release equips or
     * unequips the slot's item. See findings/quick-menu.md §2.
     */
    constexpr uintptr_t HotKeyWheelHandleInput     = 0x00701BD0;
    constexpr uintptr_t HudHotKeyInputCallSite     = 0x0077DAE9;

    /**
     * The Pip-Boy's inventory, see findings/quick-menu.md §3: whether a menu
     * is the top one (__cdecl, menu id), the InventoryMenu and its hotkey
     * wheel, shown while the gamepad's hotkey button (RB) is held.
     */
    constexpr uintptr_t IsTopMenu                  = 0x00702450;
    constexpr uint8_t   IsTopMenuPrologue[]        = { 0x55, 0x8B, 0xEC, 0x51, 0xE8, 0xB7, 0x4D, 0xDB, 0xFF, 0x85, 0xC0, 0x74 };
    constexpr uint32_t  InventoryMenuId            = 0x3EA;
    constexpr uintptr_t InventoryMenuInstance      = 0x011D9EA4;
    constexpr uintptr_t InventoryMenuHotKeyWheel   = 0xE8;

    /**
     * Ammunition swap, see findings/quick-menu.md §4. A weapon's ammunition
     * (BGSAmmoForm::pAmmo) is a list form (form type 0x55, BSSimpleList of
     * forms at +0x18: form, next) when it takes several types. A swap
     * gives the process a new clip entry (the game's allocator, __cdecl
     * size; the entry's constructor, __thiscall form and count, ret 8;
     * process vtable SetCurrentAmmo) and tells the weapon's hotkey which
     * ammunition it uses (__thiscall on the player, slot and ammunition,
     * ret 8). PlayerCharacter::AmmoSwapHelper (__thiscall, animate, only if
     * empty, ret 8) is the game's own swap to the next type held.
     */
    constexpr uint8_t   FormTypeList               = 0x55;
    constexpr uintptr_t WeaponAmmo                 = 0xA8;
    constexpr uintptr_t ListFormItems              = 0x18;
    constexpr uintptr_t ProcessSetCurrentAmmoSlot  = 0x168;
    constexpr uintptr_t GameAllocate               = 0x00401000;
    constexpr uint8_t   GameAllocatePrologue[]     = { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x50, 0xE8, 0x14, 0x00, 0x00, 0x00 };
    constexpr uintptr_t InventoryEntryConstruct    = 0x004BC550;
    constexpr uint8_t   InventoryEntryConstructPrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x4B, 0xD6, 0xEE, 0x00, 0x64, 0xA1 };
    constexpr uintptr_t SetAmmoForHotKey           = 0x004BFB70;
    constexpr uint8_t   SetAmmoForHotKeyPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8D, 0x45, 0x0C, 0x50, 0x8B };
    constexpr uintptr_t AmmoSwapHelper             = 0x009462C0;
    constexpr uint8_t   AmmoSwapHelperPrologue[]   = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x2B, 0x7F, 0xF1, 0x00, 0x64, 0xA1 };

    /**
     * The HUD's colour, the uHUDColor:Interface setting (value at +4,
     * 0xRRGGBBAA)
     */
    constexpr uintptr_t HudColorSetting            = 0x011D8AD4;

    /**
     * Physics grab with the hands, see findings/grab.md §8. The VR springs
     * are worked from the call to PlayerCharacter::HandlePhysicsGrab
     * (__thiscall, frame time, ret 4) in PlayerCharacter::Update, on the
     * main thread before the AI threads step Havok.
     */
    constexpr uintptr_t PhysicsGrabCallSite        = 0x0094363C;
    constexpr uintptr_t HandlePhysicsGrab          = 0x0095F6C0;

    /**
     * Havok ray picks as PlayerCharacter::CreateMouseSpring casts them:
     * bhkPickData (0xB0 bytes, 16-aligned, no destructor) built by its
     * constructor and setters (__thiscall; positions in game units, the
     * filter by value), cast by bhkWorld::PickObject (vtable slot, returns
     * a bool). GethkRigidBody returns the body hit or null; the hit fraction
     * is a float in the pick. The ray's filter is the item pick layer with
     * the player's collision group (MobileObject::GetCollisionFilter,
     * __thiscall, writes the filter to its argument), so it skips the
     * player and what the player holds. NI2HK scales game units to Havok
     * units, set when the game starts.
     */
    constexpr uintptr_t PickDataConstruct          = 0x004A3C20;
    constexpr uint8_t   PickDataConstructPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x4D, 0xFC, 0xE8, 0x91 };
    constexpr uintptr_t PickDataSetFilter          = 0x004A3F70;
    constexpr uintptr_t PickDataSetFrom            = 0x004A3DA0;
    constexpr uintptr_t PickDataSetLength          = 0x007F68A0;
    constexpr uintptr_t PickDataGetRigidBody       = 0x00C66FD0;
    constexpr uintptr_t PickDataHitFraction        = 0x40;
    constexpr size_t    PickDataSize               = 0xB0;
    constexpr uintptr_t WorldPickObjectSlot        = 0xC8;
    constexpr uintptr_t GetCollisionFilter         = 0x00931ED0;
    constexpr uint32_t  LayerItemPick              = 0x24;
    constexpr uint32_t  FilterGroupShift           = 16;
    constexpr uint32_t  FilterKeptBits             = 0x7FFF;
    constexpr uintptr_t HavokScale                 = 0x011C582C;

    /**
     * From a body to its reference: bhkCollisionObject::Getbhk (__cdecl,
     * the hkpRigidBody), whose scene object is at NiCollisionObject+0x08,
     * then TESObjectREFR::FindReferenceFor3D (__cdecl). A reference's cell
     * (TESObjectREFR::GetParentCell, __thiscall) and the cell's bhkWorld
     * (TESObjectCELL::GetbhkWorld, __thiscall); a bhkRefObject's Havok
     * object is at +0x08. TESObjectREFR::GetObjectReference (__thiscall)
     * is compared with the two ash pile forms, which the game never grabs.
     */
    constexpr uintptr_t CollisionObjectForBody     = 0x004B5A20;
    constexpr uintptr_t CollisionSceneObject       = 0x08;
    constexpr uintptr_t FindReferenceFor3D         = 0x0056F930;
    constexpr uint8_t   FindReferenceFor3DPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14, 0x8B, 0x45, 0x08, 0x89, 0x45, 0xFC };
    constexpr uintptr_t RefGetParentCell           = 0x008D6F30;
    constexpr uintptr_t CellGetWorld               = 0x004543C0;
    constexpr uintptr_t RefObjectHavok             = 0x08;
    constexpr uintptr_t RefGetBaseForm             = 0x007AF430;

    /**
     * From a reference to its first body, as HandlePhysicsGrab finds the
     * body of the activation target: the reference's 3D (RefGet3DSlot),
     * FindFirstCollisionObject (__cdecl, the scene object, walks the
     * children) and bhkCollisionObject::GetRigidBody (__thiscall, the
     * bhkRigidBody, whose hkpRigidBody is at RefObjectHavok).
     */
    constexpr uintptr_t FindFirstCollisionObject   = 0x004B5260;
    constexpr uint8_t   FindFirstCollisionObjectPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0xC7, 0x45, 0xFC, 0x00, 0x00, 0x00 };
    constexpr uintptr_t CollisionObjectGetBody     = 0x006FA820;
    constexpr uintptr_t AshPileForm1               = 0x011CA27C;
    constexpr uintptr_t AshPileForm2               = 0x011CA280;

    /**
     * Havok 7.1 bodies (hkpRigidBody): the world (null outside of one), the
     * collision filter, the motion type (4 keyframed, 5 fixed), the
     * inverse mass, the rotation's three columns, the position and the
     * centre of mass (the swept transform's m_centerOfMass1), all
     * hkVector4 in Havok units. An action's world is at +0x08 too.
     * hkpEntity::activate (__thiscall) wakes the body;
     * hkpWorld::updateCollisionFilterOnEntity (__thiscall, entity, update
     * mode 0, shape collections 1, ret 0xC) applies a new filter.
     */
    constexpr uintptr_t HavokObjectWorld           = 0x08;
    constexpr uintptr_t BodyFilter                 = 0x2C;
    constexpr uintptr_t BodyMotionType             = 0xE8;
    constexpr uint8_t   MotionKeyframed            = 4;
    constexpr uint8_t   MotionFixed                = 5;
    constexpr uintptr_t BodyInverseMass            = 0x1AC;
    constexpr uintptr_t BodyRotation               = 0xF0;
    constexpr uintptr_t BodyPosition               = 0x120;
    constexpr uintptr_t BodyCentreOfMass           = 0x140;
    constexpr uintptr_t EntityActivate             = 0x00C9C1D0;
    constexpr uintptr_t WorldUpdateFilter          = 0x00C946E0;
    constexpr uint8_t   WorldUpdateFilterPrologue[] = { 0x81, 0xEC, 0x30, 0x08, 0x00, 0x00, 0x53, 0x8B, 0xD9, 0x83, 0xBB, 0x94 };

    /**
     * A mouse spring as CreateMouseSpring makes one: the info's constructor
     * (__thiscall, 0x40 bytes, 16-aligned: +0x04 body, +0x10 point in the
     * body's frame and +0x20 target, Havok units, +0x30 damping, +0x34
     * elasticity, +0x38 maximum relative force, +0x3C object damping), the
     * game's NiNew (__cdecl size), bhkMouseSpringAction's constructor
     * (__thiscall, the info) and NiPointer assignment (__thiscall on the
     * pointer). bhkUnaryAction::Add (vtable, the bhkWorld) and
     * bhkAction::Remove (vtable, nothing when out of a world).
     * SetMousePosition (__thiscall, a point in game units) moves the
     * target. The Z grab's settings (values at SettingValue) give the
     * spring's constants and the heaviest body a hand lifts.
     */
    constexpr uintptr_t SpringInfoConstruct        = 0x004B4F40;
    constexpr uint8_t   SpringInfoConstructPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x4D, 0xFC, 0xE8, 0x61 };
    constexpr size_t    SpringInfoSize             = 0x40;
    constexpr uintptr_t SpringInfoBody             = 0x04;
    constexpr uintptr_t SpringInfoLocalPoint       = 0x10;
    constexpr uintptr_t SpringInfoTarget           = 0x20;
    constexpr uintptr_t SpringInfoDamping          = 0x30;
    constexpr uintptr_t SpringInfoElasticity       = 0x34;
    constexpr uintptr_t SpringInfoMaxForce         = 0x38;
    constexpr uintptr_t SpringInfoObjectDamping    = 0x3C;
    constexpr uintptr_t NiNew                      = 0x00AA13E0;
    constexpr uint8_t   NiNewPrologue[]            = { 0x51, 0x8B, 0x44, 0x24, 0x08, 0x85, 0xC0, 0x75, 0x05, 0xB8, 0x01, 0x00 };
    constexpr size_t    SpringSize                 = 0x10;
    constexpr uintptr_t SpringConstruct            = 0x004B5040;
    constexpr uint8_t   SpringConstructPrologue[]  = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0xF8, 0xAA, 0xF1, 0x00, 0x64, 0xA1 };
    constexpr uintptr_t SpringAssign               = 0x0066B0D0;

    /**
     * The hkpMouseSpringAction (a bhkMouseSpringAction's Havok object):
     * applyAction (0x00CBB1E0, vtable 0x010C8E94) clamps each step's
     * impulse to this float times the body's mass and the step's time.
     * The hkpWorld's gravity, an hkVector4 in Havok units per second
     * squared.
     */
    constexpr uintptr_t SpringActionMaxForce       = 0x48;
    constexpr uintptr_t WorldGravity               = 0x10;

    /**
     * Turning a held body (findings/grab.md §13): the action's body, its
     * hkArray of callbacks (+0x54 data, +0x58 size, +0x5C capacity with
     * bit 31 "storage not the array's to free"), called by applyAction
     * after the impulse as __cdecl (action, hkStepInfo, impulse); the
     * loop is checked so that a different build is not trusted. The step's
     * time at hkStepInfo +0x08. A body's linear and angular velocities
     * (hkpMotion +0xD0 and +0xE0) and the game's setters (__thiscall, an
     * hkVector4, ret 4: wake the body and call the motion's virtual
     * setter unless the velocity is unchanged).
     */
    constexpr uintptr_t SpringActionBody           = 0x18;
    constexpr uintptr_t SpringActionCallbacks      = 0x54;
    constexpr uint32_t  HavokArrayForeignStorage   = 0x80000000u;
    constexpr uintptr_t SpringCallbackLoop         = 0x00CBB4B0;
    constexpr uint8_t   SpringCallbackLoopBytes[]  = { 0x8B, 0x4E, 0x54, 0x8B, 0x04, 0xB9, 0x8D, 0x54, 0x24, 0x20, 0x52, 0x53, 0x56, 0xFF, 0xD0 };
    constexpr uintptr_t StepInfoDeltaTime          = 0x08;
    constexpr uintptr_t BodyLinearVelocity         = 0x1B0;
    constexpr uintptr_t BodyAngularVelocity        = 0x1C0;
    constexpr uintptr_t BodySetLinearVelocity      = 0x005616D0;
    constexpr uintptr_t BodySetAngularVelocity     = 0x00561800;
    constexpr uint8_t   BodySetVelocityPrologue[]  = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x89, 0x4D, 0xFC, 0x51, 0xD9, 0x05 };
    constexpr uintptr_t SpringAddSlot              = 0x9C;
    constexpr uintptr_t SpringRemoveSlot           = 0xA0;
    constexpr uintptr_t SpringSetTarget            = 0x008C5D90;
    constexpr uint8_t   SpringSetTargetPrologue[]  = { 0x53, 0x8B, 0xDC, 0x51, 0x83, 0xE4, 0xF0, 0x83, 0xC4, 0x04, 0x55, 0x8B };
    constexpr uintptr_t SpringDampingSetting       = 0x011D0358;
    constexpr uintptr_t SpringElasticitySetting    = 0x011CFEEC;
    constexpr uintptr_t SpringObjectDampingSetting = 0x011D08C8;
    constexpr uintptr_t SpringMaxForceSetting      = 0x011D0FFC;
    constexpr uintptr_t GrabMaxWeightSetting       = 0x011D1230;

    /**
     * What the game does around its own grab: the OnGrab and OnRelease
     * script blocks (Script::SetActionFlag, __cdecl with no form, the
     * reference's extra data at +0x44 and the flag),
     * TESObjectREFR::AddChange (vtable, 4 so the new position is saved),
     * ExtraDataList::NotifyGuardsAboutActivation (__thiscall, the
     * reference and the player) and RemoveExtra (__thiscall, type 0x7C).
     */
    constexpr uintptr_t SetActionFlag              = 0x005AC750;

    /**
     * Putting a held object in the inventory, see findings/grab.md §17:
     * TESObjectREFR::Activate (__thiscall: action reference, bool, bound
     * object, count; returns bool in AL, ret 0x10), the game's activation
     * with its scripts, ownership and pick-up of items. The reference's base
     * object is at +0x20; the form types that go into an inventory.
     */
    constexpr uintptr_t RefActivate                = 0x00573170;
    constexpr uint8_t   RefActivatePrologue[]      = {
      0x55, 0x8B, 0xEC, 0x81, 0xEC, 0x38, 0x01, 0x00, 0x00, 0xA1, 0xBC, 0x16, 0x1C, 0x01, 0x33, 0xC5,
    };
    constexpr uintptr_t RefBaseForm                = 0x20;
    constexpr uint8_t   InventoryFormTypes[]       = {
      0x18, 0x19, 0x1A, 0x1D, 0x1E, 0x1F, 0x28, 0x29, 0x2E, 0x2F, 0x31, 0x67, 0x6C, 0x73, 0x74,
    };
    constexpr uintptr_t RefExtraData               = 0x44;
    constexpr uint32_t  ActionOnGrab               = 0x80000;
    constexpr uint32_t  ActionOnRelease            = 0x100000;
    constexpr uintptr_t RefAddChangeSlot           = 0x48;
    constexpr uint32_t  ChangeMoved                = 4;
    constexpr uintptr_t NotifyGuards               = 0x004213C0;
    constexpr uintptr_t RemoveExtra                = 0x00410140;
    constexpr uint8_t   ExtraGuarded               = 0x7C;

    /**
     * A keyframed sphere per hand that pushes objects, made as
     * Explosion::Init3D and PlayerCharacter::SetParentCell make bodies of
     * their own (findings/grab.md §18): bhkSphereShape's constructor
     * (__thiscall: radius, whether it is in game units; 0x14 bytes from
     * NiNew) and its material (MT_SKIN), bhkRigidBodyCinfo's constructor
     * (__thiscall, 0xE0 bytes, 16-aligned) with the filter at +0x00 and
     * again at +0x20 (the hkpRigidBodyCinfo), SetShape (__thiscall, the
     * bhkShape), the position (hkVector4, Havok units) and the motion
     * type, its destructor (__thiscall), and bhkRigidBody's constructor
     * (__thiscall, the info; 0x1C bytes from NiNew), whose vtable is
     * checked. bhkRigidBody's vtable: Add (the bhkWorld), Remove and
     * SetPosition (an hkVector4, Havok units). NiPointer assignment
     * (SpringAssign) is the same for every NiRefObject.
     */
    constexpr uintptr_t SphereShapeConstruct       = 0x0056E950;
    constexpr uint8_t   SphereShapeConstructPrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x58, 0x73, 0xEF, 0x00, 0x64, 0xA1 };
    constexpr size_t    SphereShapeSize            = 0x14;
    constexpr uintptr_t ShapeMaterial              = 0x10;
    constexpr uint32_t  MaterialSkin               = 7;
    constexpr uintptr_t BodyInfoConstruct          = 0x00C8F510;
    constexpr uint8_t   BodyInfoConstructPrologue[] = { 0x6A, 0xFF, 0x68, 0xD8, 0x24, 0xF3, 0x00, 0x64, 0xA1, 0x00, 0x00, 0x00 };
    constexpr uintptr_t BodyInfoDestruct           = 0x0056D730;
    constexpr uint8_t   BodyInfoDestructPrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x4D, 0xFC, 0xE8, 0x41 };
    constexpr uintptr_t BodyInfoSetShape           = 0x0056F110;
    constexpr uint8_t   BodyInfoSetShapePrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x4D, 0x08, 0xE8, 0x31 };
    constexpr size_t    BodyInfoSize               = 0xE0;
    constexpr uintptr_t BodyInfoFilter             = 0x00;
    constexpr uintptr_t BodyInfoHavokFilter        = 0x20;
    constexpr uintptr_t BodyInfoPosition           = 0x30;
    constexpr uintptr_t BodyInfoMotionType         = 0xD4;
    constexpr uintptr_t RigidBodyConstruct         = 0x0056D380;
    constexpr uint8_t   RigidBodyConstructPrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x63, 0x71, 0xEF, 0x00, 0x64, 0xA1 };
    constexpr size_t    RigidBodySize              = 0x1C;
    constexpr uintptr_t RigidBodyVtable            = 0x010301B4;
    constexpr uintptr_t RigidBodyAddSlot           = 0x9C;
    constexpr uintptr_t RigidBodyRemoveSlot        = 0xA0;
    constexpr uintptr_t RigidBodySetPositionSlot   = 0xDC;

    /**
     * bhkCollisionFilter (findings/grab.md §18): layer L_DEBRIS_SMALL,
     * which meets static, clutter, props, debris and corpses but not
     * projectiles, triggers, water, the item and line of sight picks or
     * character controllers; and the filter's "no collision" bit, tested
     * before anything else.
     */
    constexpr uint32_t  LayerDebrisSmall           = 19;
    constexpr uint32_t  FilterNoCollision          = 0x4000;

    /**
     * PlayerCharacter::Update calls ForceGrenadeHold (__thiscall) on every
     * frame the player is not in control, where it does not reach
     * HandlePhysicsGrab.
     */
    constexpr uintptr_t NotInControlCallSite       = 0x0093F954;
    constexpr uintptr_t ForceGrenadeHold           = 0x009481D0;

    /**
     * bhkWorld::IsBatchingAdds (__thiscall, findings/grab.md §18.5): while
     * a cell loads, the world queues the bodies added to it and adds them
     * later, so a body just added is not in the world yet.
     */
    constexpr uintptr_t WorldIsBatchingAdds        = 0x00930C50;
    constexpr uint8_t   WorldIsBatchingAddsBytes[] = {
      0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x8B, 0x45, 0xFC, 0x33, 0xC9, 0x3B, 0x48, 0x18 };

    /**
     * PlayerCharacter::SetParentCell(TESObjectCELL*) (__thiscall, virtual):
     * the player moves to another cell, possibly with another bhkWorld; the
     * game moves its camera sphere there (findings/grab.md §18.5).
     */
    constexpr uintptr_t PlayerSetParentCellSlot    = 0x0108AC64;
    constexpr uintptr_t PlayerSetParentCell        = 0x0094CAE0;

    /**
     * Message box on the main menu (findings/laa.md "In-game prompt"):
     * - StartMenu::DoIdle calls StartMenu::MainMenuIdle (__thiscall, returns
     *   false in the pause menu) on every frame at MainMenuIdleCallSite;
     * - StartMenu flags (StartMenuFlags): the initial load's pre-fade, the
     *   fade-in of the main menu and the "loading content" message;
     * - MessageMenuGlobal: MessageMenu*, null while no message box is open;
     * - ShowMessageBox (above): __cdecl (text, icon, title, callback, value
     *   of the first button, type, alpha, width, buttons..., null). A button
     *   click stores the first button's value plus the button's index, then
     *   calls the callback (__cdecl, no argument);
     * - GetMessageMenuResult: __cdecl, returns that value and clears it.
     */
    constexpr uintptr_t MainMenuIdleCallSite         = 0x007CFA8C;
    constexpr uintptr_t MainMenuIdle                 = 0x007D5830;
    constexpr uint32_t  StartMenuFadeIn              = 0x10;
    constexpr uint32_t  StartMenuContentMessage      = 0x400;
    constexpr uint32_t  StartMenuPreFade             = 0x80000;
    constexpr uintptr_t MessageMenuGlobal            = 0x011DA4F0;
    constexpr uint32_t  MessageBoxStartMenuType      = 0x12;
    constexpr uintptr_t GetMessageMenuResult         = 0x00703FA0;
    constexpr uint8_t   GetMessageMenuResultPrologue[] = {
      0x55, 0x8B, 0xEC, 0x51, 0xE8, 0x67, 0x32, 0xDB, 0xFF, 0x8A, 0x80, 0xE4, 0x00, 0x00, 0x00 };
    constexpr uint8_t   ShowMessageBoxPrologue[]     = {
      0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0xE8, 0x85, 0x33, 0xDB, 0xFF };

    /**
     * A living actor's limb held by a hand (findings/grab.md §19): the
     * actor's bhkRagdollController (Actor +0xAC) and its hit reaction
     * ("ragdoll feedback"), which Actor::HitMe starts with
     * SetRagdollFeedbackActive(true) (__thiscall, one byte argument): the
     * bones of the race's feedback list become dynamic bodies driven
     * towards the animation, for fFeedbackTimeMS (3000) from the last call.
     * HitMe only starts it when the ragdoll's animation (+0x41) and the
     * feedback (+0x28D) are enabled, the actor is conscious and its
     * process's sit state is 0. +0x28E tells whether it runs.
     * It asks Havok for MOTION_DYNAMIC (1), which a body never keeps: it
     * becomes MOTION_SPHERE_INERTIA (2), MOTION_BOX_INERTIA (3) or
     * MOTION_THIN_BOX_INERTIA (6), the types bhkRigidBody::IsMotionTypeDynamic
     * (0x00C8CCE0) accepts.
     */
    constexpr uintptr_t ActorRagdollController       = 0xAC;
    constexpr uintptr_t RagdollAnimEnabled           = 0x41;
    constexpr uintptr_t RagdollFeedbackEnabled       = 0x28D;
    constexpr uintptr_t RagdollFeedbackActive        = 0x28E;
    constexpr uintptr_t RagdollSetFeedbackActive     = 0x00C7B6A0;
    constexpr uintptr_t RagdollSetFeedbackActiveCallSite = 0x0089CB0B;
    constexpr uintptr_t ActorIsUnconscious           = 0x00437BD0;
    constexpr uintptr_t ActorIsUnconsciousCallSite   = 0x0089CA82;
    constexpr uint8_t   MotionDynamic                = 1;
    constexpr uint8_t   MotionBoxInertia             = 3;
    constexpr uint8_t   MotionThinBoxInertia         = 6;

    /**
     * The reaction's work while it runs (findings/grab.md §19.4):
     * bhkRagdollController::DoRagdollAnim calls DoRagdollFeedback
     * (__thiscall, no argument; it draws the feedback bones between the
     * ragdoll's pose and the animation's and ends the reaction once its timer
     * expires) only when the INI setting bRagdollFeedback:RagdollAnim is
     * set (Setting object, bool at SettingValue), which Fallout_default.ini
     * turns off. The call right after it, UpdateDebugLines(2) (__thiscall,
     * one argument), always runs, before SetSGPoseLocalSpace.
     */
    constexpr uintptr_t RagdollDoFeedback            = 0x00C7C870;
    constexpr uintptr_t RagdollDoFeedbackCallSite    = 0x00C7D7CE;
    constexpr uintptr_t RagdollUpdateDebugLines      = 0x00C7CB50;
    constexpr uintptr_t RagdollFeedbackPoseCallSite  = 0x00C7D7D7;
    constexpr uintptr_t RagdollFeedbackSetting       = 0x01267C54;

    /**
     * What ties a reaction's dynamic bodies to the animation (findings/grab.md
     * §19.11). UpdateRagdollRigidBodies calls
     * hkaRagdollRigidBodyController::driveToPose (bhkRagdollController +0x4C)
     * once per frame, which sets each body's velocity from
     * hkaKeyFrameHierarchyUtility::ControlData, scaled per body by
     * BodyData::m_boneWeights (controller +0x18 + 0x10, null by default);
     * a weight of 0 leaves the body's velocity alone. DoRagdollFeedback draws
     * each feedback bone with the slerp of the ragdoll's rotation (0) to the
     * animation's (1) by fCurrFeedbackInterp (+0x290), which ResetDriveGains
     * sets to the race's blend amount (share data +0x2A4, feedback +0x18,
     * +0x04). UpdateDebugLines(0) (__thiscall) comes before both, on the
     * thread that animates the actor.
     */
    constexpr uintptr_t RagdollDriveStageCallSite    = 0x00C7D6F7;
    constexpr uintptr_t RagdollRbController          = 0x4C;
    constexpr uintptr_t RagdollFeedbackInterp        = 0x290;
    constexpr uintptr_t RagdollShareData             = 0x2A4;
    constexpr uintptr_t RagdollShareFeedback         = 0x18;
    constexpr uintptr_t RagdollFeedbackBlend         = 0x04;
    constexpr uintptr_t RbControllerBodyCount        = 0x18;
    constexpr uintptr_t RbControllerBodies           = 0x1C;
    constexpr uintptr_t RbControllerParents          = 0x20;
    constexpr uintptr_t RbControllerBoneWeights      = 0x28;

    /**
     * NPC reactions to the player (findings/grab.md §19.3):
     * ProcessLists::CommentOnPlayerAction (0x00977CB0) makes the actor the
     * player aims at say the topic TESTopic::GetTopic(DT_TOPIC, 8) (__cdecl)
     * through Actor::StartGreetingPlayer(topic) (__thiscall), after
     * Actor::CanSpeak, IsInCombat, ShouldSkipFallOutBehavior(4) and
     * IsPlayerTeammate (__thiscall), and sets the shared comment timer
     * (ProcessLists +0x154) to fCommentOnPlayerActionsTimer. The call sites
     * are those of CommentOnPlayerAction. StartGreetingPlayer only speaks while
     * PlayerCharacter::fLastHelloTime (+0xE24) is negative: it holds the tick
     * of the last greeting for fHelloCooldownTime (findings/grab.md §19.12).
     * Actor::IsTalking and PlayerCharacter::GetLastAction are __thiscall.
     * A grabbed actor says the topic of a weapon aimed at it (index 8) or of
     * a shot fired near it (index 3, PLAYERFIREWEAPON, findings/grab.md §19.15).
     */
    constexpr uintptr_t TopicGetTopic                = 0x0061A2D0;
    constexpr uintptr_t TopicGetTopicCallSite        = 0x00978137;
    constexpr uintptr_t ActorStartGreetingPlayer     = 0x008BC3D0;
    constexpr uintptr_t ActorStartGreetingPlayerCallSite = 0x00978149;
    constexpr uintptr_t ActorCanSpeak                = 0x00884480;
    constexpr uintptr_t ActorCanSpeakCallSite        = 0x00977D4B;
    constexpr uintptr_t ActorIsInCombat              = 0x00493BB0;
    constexpr uintptr_t ActorIsInCombatCallSite      = 0x00977D73;
    constexpr uintptr_t ActorSkipsBehavior           = 0x008A78F0;
    constexpr uintptr_t ActorSkipsBehaviorCallSite   = 0x00977D84;
    constexpr uintptr_t ActorIsPlayerTeammate        = 0x00566950;
    constexpr uintptr_t ActorIsPlayerTeammateCallSite = 0x00977D93;
    constexpr uintptr_t ActorIsTalking               = 0x008A67F0;
    constexpr uintptr_t ActorIsTalkingCallSite       = 0x00977DCA;
    constexpr uintptr_t PlayerHasNoLastHelloTime     = 0x008BC520;
    constexpr uintptr_t PlayerHasNoLastHelloTimeCallSite = 0x008BC43F;
    constexpr uintptr_t PlayerLastHelloTime          = 0xE24;
    constexpr uintptr_t PlayerGetLastAction          = 0x00964060;
    constexpr uintptr_t PlayerGetLastActionCallSite  = 0x0096D90F;
    constexpr uintptr_t ProcessListsSingleton        = 0x011E0E80;
    constexpr uintptr_t ProcessListsCommentTimer     = 0x154;
    constexpr uintptr_t CommentOnPlayerActionsTimerSetting = 0x011D0174;
    constexpr uint32_t  DialogueTypeTopic            = 0;
    constexpr uint32_t  TopicPlayerFiring            = 3;
    constexpr uint32_t  TopicPlayerAiming            = 8;
    constexpr uint32_t  BehaviorReactToPlayerActions = 4;
    constexpr uint32_t  SitSleepSleeping             = 9;

    /**
     * Going into combat with the player as the script command StartCombat
     * does (Script::StartCombatFunction, 0x005C1750): Actor::IsGuard
     * (virtual) gives the aggressor flag, then BaseProcess::EnterCombat
     * (virtual, __thiscall, 13 stack arguments: actor, target, then the
     * flags 1, 1, 0, 0, 0, aggressor, 0, 1, 0, 1, 0). Aggression and
     * Confidence are actor values 0 and 1 (ACTOR_AGGRESSION,
     * ACTOR_CONFIDENCE: Aggressive 1, Foolhardy 4).
     */
    constexpr uintptr_t ActorIsGuardSlot             = 0x304;
    constexpr uintptr_t ProcessEnterCombatSlot       = 0x33C;
    constexpr uint32_t  AvAggression                 = 0;
    constexpr uint32_t  AvConfidence                 = 1;
    constexpr uint32_t  AvStrength                   = 5;

    /**
     * Whether an actor has a recorded line for a topic
     * (findings/grab.md §19.8). TESTopic::GetMatchingInfo_1(speaker, target)
     * (__thiscall) picks a line by its conditions, at random among the
     * random ones, whether its audio exists or not.
     * TESTopicInfo::LoadResponseList(wrapper) (__thiscall, returns wrapper)
     * reads the line's responses into a ResponseListWrapper, one pointer to
     * the first TESResponse, freed by its destructor (__thiscall).
     * TESResponse::GetAudioFullPath(speaker, quest, topic, info, BSStringT*)
     * (__thiscall) writes the voice file's path for the speaker's voice
     * type; a BSStringT is 8 bytes, its characters first, with a constructor
     * and a destructor (__thiscall). FileFinder::Locate(name, null, 0, -1)
     * (__cdecl) looks in the archives and the folders, as the lip files'
     * loading does.
     */
    constexpr uintptr_t TopicGetMatchingInfo         = 0x0061A720;
    constexpr uintptr_t TopicGetMatchingInfoCallSite = 0x008D60A7;
    constexpr uintptr_t TopicInfoLoadResponses       = 0x0061E760;
    constexpr uintptr_t TopicInfoLoadResponsesCallSite = 0x0083C5C0;
    constexpr uintptr_t ResponseListDestroy          = 0x0061F440;
    constexpr uintptr_t ResponseListDestroyCallSite  = 0x0083C645;
    constexpr uintptr_t ResponseGetAudioFullPath     = 0x00616F40;
    constexpr uintptr_t ResponseGetAudioFullPathCallSite = 0x0083D35F;
    constexpr uintptr_t BSStringConstruct            = 0x004037B0;
    constexpr uintptr_t BSStringConstructCallSite    = 0x0083D2D3;
    constexpr uintptr_t BSStringDestroy              = 0x004037D0;
    constexpr uintptr_t BSStringDestroyCallSite      = 0x0083D3B1;
    constexpr uintptr_t FileFinderLocate             = 0x00456A20;
    constexpr uintptr_t FileFinderLocateCallSite     = 0x004D530B;
    constexpr uintptr_t TopicInfoQuest               = 0x48;
    constexpr uint32_t  BSStringSize                 = 8;

    /**
     * An actor's factions and the player's reputation with them, as
     * Actor::GetFactionRank (0x008B8290) lists them:
     * Actor::GetActorBase (__thiscall), the base's list of factions,
     * ExtraDataList::GetFactionChangesExtra (__thiscall, list at +0xC or
     * null), then Actor::IntegrateFactionLists(out, size, list, changes)
     * (__thiscall, returns the count, a faction taken away leaves null).
     * TESFaction::pReputation may be null.
     * TESReputation::GetReputationLevel(axis) (__thiscall): level 0 to 3 of
     * fame (axis 1) or infamy (axis 0). The title "Idolized" is fame 3
     * without infamy (TESReputation::GetReputationTitle, 0x00616710).
     */
    constexpr uintptr_t ActorGetActorBase            = 0x004181E0;
    constexpr uintptr_t ActorGetActorBaseCallSite    = 0x008B82AC;
    constexpr uintptr_t ExtraGetFactionChanges       = 0x0042E800;
    constexpr uintptr_t ExtraGetFactionChangesCallSite = 0x008B82CB;
    constexpr uintptr_t ActorIntegrateFactionLists   = 0x008B8CA0;
    constexpr uintptr_t ActorIntegrateFactionListsCallSite = 0x008B830E;
    constexpr uintptr_t ReputationGetLevel           = 0x00616950;
    constexpr uintptr_t ReputationGetLevelCallSite   = 0x00616A9E;
    constexpr uintptr_t ActorBaseFactions            = 0x5C;
    constexpr uintptr_t FactionChangesList           = 0x0C;
    constexpr uintptr_t FactionReputation            = 0x38;
    constexpr uint32_t  MaxFactions                  = 0x80;
    constexpr uint32_t  ReputationFame               = 1;
    constexpr uint32_t  ReputationInfamy             = 0;
    constexpr uint32_t  ReputationTopLevel           = 3;

    /**
     * Actor::Move (__thiscall: seconds, NiPoint3* move, flags; virtual, the
     * same in the tables of Character and Creature; Actor::UpdateMovement
     * calls it with the move of the frame, in the actor's frame). The move
     * reaches the character controller as it is; gravity and the animation
     * are the controller's and the process's own (findings/grab.md §19.8).
     */
    constexpr uintptr_t ActorMove                    = 0x008A62B0;
    constexpr uintptr_t CharacterMoveSlot            = 0x01086CBC;
    constexpr uintptr_t CreatureMoveSlot             = 0x010872FC;

    /**
     * ActorMover::GetMoveMode (__thiscall, virtual; PlayerMover has a table
     * of its own). Actor::GetMoveMode asks it, and Actor::PickAnimations
     * picks the walk or run animation and its direction from the result, as
     * Actor::UpdateMovement gives it to Actor::Move as flags
     * (findings/grab.md §19.9). ActorMover::pActor at ActorMoverActor.
     */
    constexpr uintptr_t ActorMoverGetMoveMode        = 0x009DDB70;
    constexpr uintptr_t ActorMoverGetMoveModeSlot    = 0x0109225C;
    constexpr uintptr_t ActorMoverActor              = 0x28;

    /** Actor::IsImmobileCreature, virtual, no argument */
    constexpr uintptr_t ActorIsImmobileSlot          = 0x4B4;

    /**
     * Knocking an actor down (findings/grab.md §19.10).
     * BaseProcess::KnockExplosion (virtual, __thiscall: actor, NiPoint3 source
     * by value, force; callee cleans up) gets the actor out of its furniture
     * and makes its whole ragdoll dynamic, each limb gaining force (Havok units
     * per second) away from the source. It does nothing unless
     * Actor::CanKnockDown (__thiscall). Actor::IsKnockedOut is virtual, true
     * from then until the actor stands again.
     */
    constexpr uintptr_t ProcessKnockExplosionSlot    = 0x418;
    constexpr uintptr_t ActorCanKnockDown            = 0x008845A0;
    constexpr uintptr_t ActorCanKnockDownCallSite    = 0x0091FF3E;
    constexpr uintptr_t ActorIsKnockedOutSlot        = 0x230;

    /**
     * The script command SendAssaultAlarm on the actor itself: the crime of
     * Actor::AttackAlarm(player, minor 0, 1) (__thiscall), then
     * BaseProcess::EnterCombat with the arguments of the site's own call
     * (flags 1, then eight 0, then 1, 0).
     */
    constexpr uintptr_t ActorAttackAlarm             = 0x008C0460;
    constexpr uintptr_t ActorAttackAlarmCallSite     = 0x005DA328;

    /**
     * The player's Actor::Move: the same function in the PlayerCharacter
     * table; the hook slows the player holding an actor down without
     * touching an actor value, which a save would keep.
     */
    constexpr uintptr_t PlayerMoveSlot               = 0x0108AC8C;

    /**
     * MobileObject::Move (__thiscall: seconds, NiPoint3* move, flags), which
     * the player's Actor::Move calls after the hook above, each frame the
     * game runs (PlayerMover::Update): the move is in the actor's frame and
     * goes to bhkCharacterController::Move, or stays out of it with the
     * collisions off (findings/roomscale.md).
     */
    constexpr uintptr_t MobileObjectMove             = 0x0092F260;
    constexpr uintptr_t ActorMoveMobileCallSite      = 0x008A6339;

    /**
     * The collision of the player's capsule with a held actor.
     * bhkCollisionFilter's hkpCollidableCollidableFilter table holds
     * isCollisionEnabled(bool* result, collidable a, collidable b) (__thiscall,
     * returns result); it reads hkpCollidable's filter at CollidableFilter.
     * Character controllers are caching phantoms, whose overlaps only ask the
     * filter when they begin, so bhkPhantom::UpdateCollisionFilter (__thiscall)
     * asks again for the phantom a change concerns.
     * MobileObject::GetCharController (__thiscall), controller's phantom at
     * ControllerShapePhantom.
     */
    constexpr uintptr_t CollidableFilterEnabled      = 0x00C84880;
    constexpr uintptr_t CollidableFilterEnabledSlot  = 0x010C3C10;
    constexpr uintptr_t CollidableFilterInfo         = 0x1C;
    constexpr uintptr_t PhantomUpdateFilter          = 0x00C9F460;
    constexpr uint8_t   PhantomUpdateFilterPrologue[] = { 0x56, 0x8B, 0xF1, 0x8B, 0x06, 0x8B, 0x90, 0x98, 0x00, 0x00, 0x00 };
    constexpr uintptr_t GetCharController            = 0x009306D0;
    constexpr uintptr_t GetCharControllerCallSite    = 0x00525036;
    constexpr uintptr_t ControllerShapePhantom       = 0x594;
    constexpr uint32_t  FilterLayerMask              = 0x7F;
    constexpr uint32_t  LayerBiped                   = 0x08;
    constexpr uint32_t  LayerDeadBiped               = 0x1D;
    constexpr uint32_t  LayerCharController          = 0x1E;

    /**
     * Actor::SetWalkSpeed and SetRunSpeed (__thiscall, float, ret 4) set the
     * process's cached speeds, from which Actor::PickAnimations takes the rate
     * of the walk and run animations. BaseProcess::SetCachedValueDirty
     * (__thiscall, flags, ret 4) has them worked out again.
     */
    constexpr uintptr_t ActorSetWalkSpeed            = 0x00884FC0;
    constexpr uintptr_t ActorSetWalkSpeedCallSite    = 0x008E2504;
    constexpr uintptr_t ActorSetRunSpeed             = 0x00884FF0;
    constexpr uintptr_t ActorSetRunSpeedCallSite     = 0x008E24B7;
    constexpr uintptr_t ProcessSetCachedDirty        = 0x00884940;
    constexpr uintptr_t ProcessSetCachedDirtyCallSite = 0x0088490D;
    constexpr uint32_t  CachedWalkAndRunSpeed        = 0x3000;

    /**
     * bhkCharacterController::SetVelocityModifier(NiPoint3* displacement,
     * seconds) (__thiscall, ret 8): moves the character by the displacement,
     * game units, on top of its own move, what KnockExplosion does to an
     * actor with no ragdoll.
     */
    constexpr uintptr_t ControllerSetVelocityMod     = 0x00C6D4D0;
    constexpr uintptr_t ControllerSetVelocityModCallSite = 0x0088A355;

    /**
     * Melee hits on objects (findings/melee.md §14): Actor::ObjectHit(bool
     * power) (__thiscall, ret 4), which MeleeAttack calls for the player
     * when no actor is in reach, casts a shape from Actor::GetEyeVector
     * (call at ObjectHitEyeCallSite: __thiscall, position, direction,
     * third person, ret 0xC) and pushes the body hit along the weapon's
     * motion: from BaseProcess::GetWeaponLastPos (virtual, no argument)
     * to Actor::GetWeaponPosition(NiPoint3* out, bool) (call at
     * ObjectHitWeaponCallSite, __thiscall, ret 8, returns out), both in the
     * frame of the actor's root node. Then impact sound, decal, particles
     * and the OnHit / OnHitWith script blocks.
     */
    constexpr uintptr_t ActorObjectHit               = 0x008AE660;
    constexpr uint8_t   ActorObjectHitPrologue[]     = {
      0x53, 0x8B, 0xDC, 0x83, 0xEC, 0x08, 0x83, 0xE4, 0xF0, 0x83, 0xC4, 0x04, 0x55, 0x8B, 0x6B, 0x04 };
    constexpr uintptr_t ActorGetEyeVector            = 0x008AFF80;
    constexpr uintptr_t ObjectHitEyeCallSite         = 0x008AE7E2;
    constexpr uintptr_t ActorGetWeaponPosition       = 0x008A5340;
    constexpr uintptr_t ObjectHitWeaponCallSite      = 0x008AEBCD;
    constexpr uintptr_t ProcessWeaponLastPosSlot     = 0x460;

    /**
     * The world drawn into a texture, as TESMain::RenderMenuBackground
     * (0x00871DC0) does, findings/optics.md §7. Its calls are what install
     * checks:
     *
     * - DrawWorld: __thiscall (destination, renderedMenuMode, skipFirstPerson);
     * - BorrowRenderedTexture: __thiscall on the texture manager (renderer,
     *   type, 0, 0, 0), ReturnRenderedTexture: __thiscall (texture);
     * - RendererLock and RendererUnlock: __thiscall on the renderer;
     * - ResetMultiBounds: TES::ResetAllMultiBoundNodes, __thiscall (landscape,
     *   rooms), called before the visibility pass.
     *
     * Offsets: BSRenderedTexture spRenderedTextures[0], NiTexture renderer
     * data, NiDX9TextureData's IDirect3DBaseTexture9. TESObjectWEAP fSightFOV is
     * kData (+0xF4) + 0x1C.
     */
    constexpr uintptr_t DrawWorld                    = 0x008706B0;
    constexpr uintptr_t RendererLock                 = 0x004A0370;
    constexpr uintptr_t RendererUnlock               = 0x004A03C0;
    constexpr uintptr_t ResetMultiBounds             = 0x0045BC80;
    constexpr uintptr_t MenuBackgroundDrawWorldCall  = 0x008721A4;
    constexpr uintptr_t MenuBackgroundBorrowCall     = 0x00871EBC;
    constexpr uintptr_t MenuBackgroundReturnCall     = 0x00871EA2;
    constexpr uintptr_t MenuBackgroundLockCall       = 0x00871E6C;
    constexpr uintptr_t MenuBackgroundUnlockCall     = 0x0087232C;
    constexpr uintptr_t ResetMultiBoundsCallSite     = 0x0086EBCC;
    constexpr uintptr_t TesSingleton                 = 0x011DEA10;
    // TES, GridCellArray and TESObjectCELL::CellRenderData, game 1.4.0.525.
    constexpr uintptr_t TesCellGrid=0x08, TesObjectRoot=0x0C, TesInteriorCell=0x34;
    constexpr uintptr_t CellGridSide=0x0C, CellGridEntries=0x10;
    constexpr uintptr_t RefParentCellOffset=0x40, CellRenderDataOffset=0xC4;
    constexpr uintptr_t GeometryBuffer=0x34, BufferTrianglePoints=0x2C, BufferTriangles=0x50;
    constexpr uintptr_t ShapeDynamicData=0x0109E32C, StripsDynamicData=0x0109FC54;
    constexpr uintptr_t TextureManager               = 0x011F91A8;
    constexpr uintptr_t ImageSpaceEndOfFrameEnabled  = 0x011AD884;
    constexpr uintptr_t MainRenderingMenuBackground  = 0x9C;
    constexpr uint32_t  TextureMainMenuBackground    = 6;
    constexpr uintptr_t RenderedTextureFirst         = 0x30;
    constexpr uintptr_t WeaponSightFov               = 0x110;
    /** Path of the weapon's scope model: TESModel at +0x1E8 (TESObjectWEAP::GetScopeModel 0x00504E60) */
    constexpr uintptr_t WeaponScopeModelPath         = 0x1EC;

    /**
     * The scissor the game uses for its own scope (findings/optics.md §7):
     * EnableFullScreenScissor is __cdecl (left, top, right, bottom), and locks
     * the rectangle and the test until DisableFullScreenScissor, __cdecl ().
     * The call sites are in TESMain::DrawWorldStandard.
     */
    constexpr uintptr_t EnableFullScreenScissor      = 0x00B4F540;
    constexpr uintptr_t DisableFullScreenScissor     = 0x00B540D0;
    constexpr uintptr_t EnableScissorCallSite        = 0x00870DFD;
    constexpr uintptr_t DisableScissorCallSite       = 0x00871146;

    /**
     * ImageSpaceEffectHDR::kAdaptedLight, an ImageSpaceTexture replaced by
     * each HDR render (ImageSpaceEffectHDR::Render 0x00BADB90). Its fields:
     * bIsRenderedTexture, and spTexture, a BSRenderedTexture if that is set.
     */
    constexpr uintptr_t HdrAdaptedLight              = 0x012005A4;
    constexpr uintptr_t ImageSpaceTextureIsRendered  = 0x1;
    constexpr uintptr_t ImageSpaceTextureObject      = 0x4;

    /**
     * The game's flat scope while it aims, findings/optics.md §5 and §10:
     *
     * - SetGunScopeVisible: HUDMainMenu::SetGunScopeVisible, __cdecl (visible).
     *   Called from Interface::SetGunScopeVisible and twice from
     *   HUDMainMenu::SetMenuMode, its only callers.
     * - NodeChildAt: NiNode::GetAtChecked, __thiscall (index), called in
     *   SetMenuMode to tell that a scope model is loaded, which selects
     *   HMM_SNIPER_RIFLE and hides the HUD.
     * - ObjectSetAppCulled: NiAVObject::SetAppCulled, __thiscall (culled), the
     *   call culling the first-person root in Actor::SetIronSights.
     * - ImageSpaceIronSights: PlayerCharacter::UpdateImageSpaceIronsights,
     *   __thiscall, depth of field and full-screen motion blur.
     * - WeaponHasNightScope: TESObjectWEAP::HasNightScope, __thiscall, its only
     *   caller in PlayerCharacter::Update turns on the night vision.
     * - ActorGetIronSights: Actor::GetIronSights, __thiscall, the call giving
     *   the aim state to CombatFormulas::GetGunSpread in Actor::GetGunSkill.
     * - PlayerModLooking, PlayerModHeading: MobileObject::ModLooking and
     *   ModHeading, __thiscall (angle), the calls of PlayerCharacter::AddGunWobble
     *   swaying the player's view while it aims with a scope.
     * - WeaponUseFirstPersonAimAnims: TESObjectWEAP::GetUse1PISAnims, __thiscall,
     *   false with flags1 bit 0x40. The calls in Actor::AdjustGroupIDForAiming and
     *   Actor::SetIronSights choose the first-person aim group, the only one of
     *   the two that puts the left hand on a pistol. Both are for the player only.
     * - WeaponHasModScope: TESObjectWEAP::HasModScope, __thiscall, the call in
     *   Actor::SetIronSights that keeps the aim group of a fitted scope mod.
     */
    constexpr uintptr_t SetGunScopeVisible           = 0x0077F3C0;
    constexpr uintptr_t GunScopeVisibleCallSite      = 0x00709C48;
    constexpr uintptr_t GunScopeShowCallSite         = 0x00771C36;
    constexpr uintptr_t GunScopeHideCallSite         = 0x00771C57;
    constexpr uintptr_t NodeChildAt                  = 0x0045BC00;
    constexpr uintptr_t ScopeModelChildCallSite      = 0x007718C6;
    constexpr uintptr_t ObjectSetAppCulled           = 0x00450F90;
    constexpr uintptr_t IronSightsCullCallSite       = 0x008BB923;
    constexpr uintptr_t ImageSpaceIronSights         = 0x009650A0;
    constexpr uintptr_t ImageSpaceIronSightsCallSite = 0x00965056;
    constexpr uintptr_t WeaponHasNightScope          = 0x009442C0;
    constexpr uintptr_t NightScopeCallSite           = 0x0093F098;
    constexpr uintptr_t ActorGetIronSights           = 0x008BBC10;
    constexpr uintptr_t GunSkillIronSightsCallSite   = 0x008B0FBF;
    constexpr uintptr_t PlayerModLooking             = 0x00931E50;
    constexpr uintptr_t ScopeWobbleLookingCallSite   = 0x009634A5;
    constexpr uintptr_t PlayerModHeading             = 0x00931D30;
    constexpr uintptr_t ScopeWobbleHeadingCallSite   = 0x009634C9;
    constexpr uintptr_t WeaponUseFirstPersonAimAnims = 0x008B2BF0;
    constexpr uintptr_t AimGroupAnimsCallSite        = 0x008B2BA2;
    constexpr uintptr_t IronSightsAnimsCallSite      = 0x008BBB2E;
    constexpr uintptr_t WeaponHasModScope            = 0x004AD030;
    constexpr uintptr_t IronSightsModScopeCallSite   = 0x008BBB4A;

    /**
     * ItemChange::HasModEffectActive 0x004BD8D0, __thiscall (effect, value out,
     * ret 8), WEAPON_MOD_IRON_SITES its effect for a scope mod. TESObjectWEAP
     * kData (+0xF4) + 0x38: flags2, HasModScope and HasNightScope.
     * fDefaultWorldFOV:Display, the reference of the scope's magnification.
     */
    constexpr uintptr_t ItemModEffectValue           = 0x004BD8D0;
    constexpr uint32_t  ModEffectIronSights          = 14;
    constexpr uintptr_t WeaponFlags2                 = 0x12C;
    constexpr uint32_t  WeaponFlag2NightScope        = 0x1000;
    constexpr uint32_t  WeaponFlag2ModScope          = 0x2000;
    constexpr uintptr_t SettingDefaultWorldFov       = 0x0120315C;

    /**
     * The model loader's delayed reference queue, see findings/performance.md
     * (B4). Found in the GOG database, code identical to the Steam build.
     *
     * - ModelLoaderUpdateReferences: ModelLoader::UpdateReferencesToQueue,
     *   __thiscall, walks every bucket of pDelayedQueue (5039) and returns
     *   true once the walk is finished. Called by the IO manager's secondary
     *   queue callback (ModelLoader::UpdateSecondaryQueueCallback 0x00446E40)
     *   at ModelLoaderUpdateReferencesCallSite.
     * - ModelLoaderDelayedQueue: ModelLoader + 0x0C, a
     *   LockFreeMap<TESObjectREFR*, NiPointer<QueuedReference>>.
     * - LockFreeMapCount: uiCount (+0x18), incremented by every insertion
     *   once the node is linked (SetAt 0x0044D070) and decremented by every
     *   removal once it is unlinked (RemoveAt 0x00528CE0), reset by RemoveAll.
     */
    constexpr uintptr_t ModelLoaderUpdateReferences         = 0x00448CC0;
    constexpr uintptr_t ModelLoaderUpdateReferencesCallSite = 0x00446E62;
    constexpr uintptr_t ModelLoaderDelayedQueue             = 0x0C;
    constexpr uintptr_t LockFreeMapCount                    = 0x18;
    constexpr uint8_t   ModelLoaderUpdateReferencesPrologue[] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0x40, 0xCD, 0xEE, 0x00 };

    /**
     * Occlusion culling, see findings/performance.md §17 (GOG database,
     * checked 2026-11-22; the approach follows mrfury97's FNV Occlusion
     * Culling, whose code is not used).
     *
     * - SceneAccumulateCallSite: TESMain::DrawScene's call of
     *   BSShaderUtil::AccumulateScene (__cdecl: camera, scene graph, culling
     *   process) that gathers the main view (the bMTRendering branch before
     *   it uses AccumulateSceneList instead);
     * - SceneOpaqueCallSite: its call of BSShaderUtil::
     *   RenderScenePreResolveDepth (__cdecl: camera, accumulator, 1) right
     *   after, which draws the opaque part: the depth buffer then holds the
     *   finished scene (the game's VATS query follows);
     * - the OnVisible slot (53) of BSFadeNode (every placed object's root),
     *   BSTreeNode (SpeedTree trees and shrubs) and BSMultiBoundNode (land
     *   quadrants, terrain LOD chunks, grass groups), __thiscall: culling
     *   process. Skipping it is what the culler does with what lies outside
     *   the view;
     * - NiDX9Renderer: the view (relative to RendererPosAdjust) and
     *   projection D3D matrices of the camera last set, its inverse view
     *   (row 4: the camera's position minus RendererPosAdjust) and
     *   m_bDeviceLost;
     * - BSFadeNode::pLinkedObj, the object's reference; NiAVObject flag bit
     *   0 (APP_CULLED) hides a node;
     * - BSMultiBoundNode::spMultiBound, BSMultiBound::spShape and the AABB
     *   shape's centre and half extents; BSMultiBoundShape::WithinFrustum
     *   (vtable +0x9C, __thiscall: NiFrustumPlanes*) tested against the
     *   culling process's planes (+0x2C);
     * - NiRTTI: name (+0x00) and base (+0x04), from GetRTTI
     *   (ObjectGetRttiSlot).
     */
    constexpr uintptr_t SceneAccumulateCallSite       = 0x0087415B;
    constexpr uintptr_t SceneOpaqueCallSite           = 0x00874180;
    constexpr uintptr_t RenderScenePreResolveDepth    = 0x00B6BA20;
    constexpr uintptr_t FadeNodeOnVisibleSlot         = 0x010A9064;
    constexpr uintptr_t FadeNodeOnVisible             = 0x00B4E490;
    constexpr uintptr_t TreeNodeOnVisibleSlot         = 0x010669B8;
    constexpr uintptr_t TreeNodeOnVisible             = 0x0066BF50;
    constexpr uintptr_t MultiBoundNodeOnVisibleSlot   = 0x010C1DE8;
    constexpr uintptr_t MultiBoundNodeOnVisible       = 0x00C46F60;
    constexpr uintptr_t RendererD3DView               = 0x980;
    constexpr uintptr_t RendererD3DProj               = 0x9C0;
    constexpr uintptr_t RendererInvView               = 0xA40;
    constexpr uintptr_t RendererDeviceLost            = 0x6FC;
    constexpr uintptr_t FadeNodeLinkedRef             = 0xCC;
    constexpr uint32_t  ObjectAppCulled               = 0x1;
    constexpr uintptr_t MultiBoundNodeBound           = 0xAC;
    constexpr uintptr_t MultiBoundShape               = 0x0C;
    constexpr uintptr_t MultiBoundAabbVtable          = 0x0101E8E4;
    constexpr uintptr_t MultiBoundAabbCentre          = 0x0C;
    constexpr uintptr_t MultiBoundAabbHalfExtents     = 0x18;
    constexpr uintptr_t MultiBoundWithinFrustumSlot   = 0x9C;
    constexpr uintptr_t CullerPlanes                  = 0x2C;
    constexpr uintptr_t NiNodeRtti                    = 0x011F4428;
    constexpr uintptr_t NiGeometryRtti                = 0x011F4ACC;
    constexpr uintptr_t RttiName                      = 0x00;
    constexpr uintptr_t RttiBase                      = 0x04;

    /** Form types (TESForm +0x04) of the references occlusion culling sorts */
    constexpr uint8_t   FormTypeTalkingActivator      = 22;
    constexpr uint8_t   FormTypeTerminal              = 23;
    constexpr uint8_t   FormTypeDoor                  = 28;
    constexpr uint8_t   FormTypeLight                 = 30;
    constexpr uint8_t   FormTypePlaceableWater        = 35;
    constexpr uint8_t   FormTypeCharacter             = 59;
    constexpr uint8_t   FormTypeCreature              = 60;
    constexpr uint8_t   FormTypeMissileProjectile     = 61;
    constexpr uint8_t   FormTypeFlameProjectile       = 64;
    constexpr uint8_t   FormTypeContinuousBeam        = 105;

    /** ENUM_LOD_MULT values of BSFadeNode::eMultType (FadeNodeLodMultType) */
    constexpr uint32_t  LodMultActors                 = 3;
    constexpr uint32_t  LodMultDistantLod             = 6;
    constexpr uint32_t  LodMultActorBodyPart          = 7;
    constexpr uint32_t  LodMultInvisible              = 9;

    /**
     * Items consumed by hand (B42 Inject's animations), see
     * findings/consumables.md §7. Found in the GOG database (code addresses
     * equal the Steam build's), prologues compared there.
     *
     * - The quick wheel's use (HotKeyWheelUse) sends an ingestible to
     *   Actor::EquipObject at once (Actor::QueueEquipObject queues only
     *   weapons, armour and ammunition), which drinks it and plays the
     *   item's consume sound by its editor ID (AlchemyConsumeSound, a
     *   TESSound*; none plays when it is null, as for items without one).
     * - A poison (EffectItemListCanBePoison, __thiscall on the item's
     *   effect list at AlchemyEffectList, returns a bool in AL) is put on
     *   the weapon instead.
     * - The item's model path (TESModel::strModel's characters) is at
     *   AlchemyModelPath, from the Meshes folder.
     * - The item's file: its form ID's high byte is its load order index,
     *   DataHandlerGetCompiledFile (__thiscall on the data handler: index,
     *   up to 0xFE) gives the TESFile, whose name is at TesFileName.
     */
    constexpr uint8_t   FormTypeAlchemy               = 0x2F;
    constexpr uintptr_t AlchemyEffectList             = 0x3C;
    constexpr uintptr_t AlchemyModelPath              = 0x50;
    constexpr uintptr_t AlchemyConsumeSound           = 0xC8;
    constexpr uintptr_t EffectItemListCanBePoison     = 0x00405DA0;
    constexpr uint8_t   EffectItemListCanBePoisonPrologue[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14, 0x89, 0x4D, 0xF4, 0x8B, 0x45, 0xF4 };
    constexpr uintptr_t DataHandlerGetCompiledFile    = 0x00465010;
    constexpr uint8_t   DataHandlerGetCompiledFilePrologue[] = { 0x55, 0x8B, 0xEC, 0x51, 0x89, 0x4D, 0xFC, 0x83, 0x7D, 0x08, 0x00, 0x7C };
    constexpr uintptr_t TesFileName                   = 0x20;

  }

}
