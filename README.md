# WheelMod Classic

Steering wheel, pedals, paddle gearbox and force feedback for the classic GTAs:
**San Andreas, Vice City, GTA III and GTA 2**. It is the sibling of WheelModCE (GTA IV) and is built the same way:
a patcher makes the game load the mod by itself. No ASI loader, no other mods needed.

## Status (Dec 2026)

| Part | State |
|---|---|
| Shared core (wheel input, force feedback, gearbox, buttons, settings, logs, patcher) | **done, tested** |
| GTA San Andreas (1.0 US) game layer | waiting for gta_sa.exe |
| GTA Vice City (1.0) game layer | **working, tested in the game** (cars: steering, pedals, handbrake, FFB, buttons) - bikes, boats, helicopters later |
| GTA III (1.0) game layer | **working, tested in the game** (steering, pedals, handbrake, FFB, buttons) |
| GTA 2 game layer | waiting for gta2.exe |

## Installing: two modes, the patcher picks

- **Unprotected exe** (Steam, Rockstar Launcher, downgraded/1.0 exes): the patcher adds the mod to the
  exe's start-up and keeps a backup (`<exe>.wmbak`).
- **Copy-protected disc exe** (SafeDisc or SecuROM): the exe is **never edited**, so the disc check stays as it is.
  The mod DLL is copied in as `dinput8.dll` (loader mode). Windows loads it from the game folder; it passes every
  DirectInput call on to the real one and puts its hooks in on the game's first DirectInput call, after the
  protection has decrypted the game's code. If another mod already uses `dinput8.dll` (an ASI loader), that file
  becomes `dinput8_next.dll` and keeps working.
- `<patcher> loader` forces loader mode for any exe; `<patcher> restore` removes the mod in both modes.
- SafeDisc discs on Windows 10/11 also need SafeDiscShim (github.com/RibShark/SafeDiscShim) and the disc in the drive.

The game layers are written against the real exe, not against address lists from the internet:
every hook is checked in the exe before it is used, so a wrong address can't crash the game.

## How it is built

```
core/              everything that is the same in every game
  mod.c            settings, log, wheel on/off (F7), take-over, ties it all together (wm_frame)
  input.c          any wheel/pedals/stick through the Windows joystick API (any brand)
  actions.c        wheel buttons -> Horn, Handbrake, WheelOnOff, Key:<key>, plus the game's own actions
  gearbox.c        paddles: R-N-1-2-..., auto-clutch, throttle cut, clutch pedal overrides
  forcemodel.c     force feedback from the car's movement (centring, damping, tyre force, bumps, crashes)
  ffb.c            DirectInput constant-force effect (same as WheelModCE, measured on the T248)
  pepatch.c        adds the mod DLL to the game exe's imports (keeps a backup); detects SafeDisc/SecuROM
  proxy.c          loader mode: the DLL as dinput8.dll, for exes that must not be edited
  patcher.c        the patcher program
  game.h           the contract between the core and a game layer
games/<game>/      info.c (names, actions, default buttons), patcher_cfg.h (exe and DLL name), game.c (hooks)
tests/             test_core.c (runs on Linux), stub_game.c (link test)
```

A game layer only has to: check the exe version, hook the place where the game reads the player's
controls for the vehicle, fill in `wm_in` (position, direction, steering lock, gears) and write `wm_out`
(steering, gas, brake, handbrake, gear) into the car. Its own buttons (Nitro, Hydraulics, Siren) go
through `game_action()`.

## Force feedback strength

Force feedback runs in a small helper program (`WheelModFFB.exe`), outside the game: old games run with
Windows compatibility fixes that stop wheel drivers from creating force effects inside the game process.
Strength is `FfbGain` in the ini times the wheel driver's **Constant** slider (the mod sends everything as a
constant force). It's a matter of taste - few people drive at full force.

## Per game

- **San Andreas**: steering, pedals, handbrake, paddle gearbox, force feedback, plus **Nitro** and
  **Hydraulics** (hold) and **Siren** on buttons. Motorbikes and bicycles get wheel steering too.
- **Vice City / GTA III**: the same, with Siren as the game action. Same engine family as SA,
  so their layers will be close to the SA one.
- **GTA 2**: top-down. Wheel steering, pedals, handbrake and force feedback (wheel + FFB only).

## Build

Needs clang, lld-link and llvm-dlltool (LLVM). No Windows SDK.

```
./build.sh sa          # bin/sa/WheelModSA.dll + WheelModSA-Patcher.exe  (vc, iii, gta2 alike)
./build.sh linktest    # core with a stub game layer: checks that everything links
sh tests/run.sh        # gearbox, force feedback and patcher tests
```

## Licence

PolyForm Noncommercial 1.0.0, like WheelModCE.
