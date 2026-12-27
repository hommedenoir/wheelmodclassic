# GTA San Andreas 1.0 - addresses used by WheelModSA

Read from gta_sa.exe 1.0 EU (SecuROM disc exe, 14,386,176 bytes; game code is plain). 1.0 US uses the same
addresses for everything below. Version check: `*(u32*)0x8245BC == 0x94BF` (EU) / `*(u32*)0x82457C == 0x94BF` (US).

| What | Address |
|---|---|
| CAutomobile::ProcessControlInputs(uint8) | 0x6AD690 (`83 EC 18 53 8A 5C 24 20`) |
| vtable slots holding it (slot 24) | 0x871180, 0x871838, 0x871C88 |
| FindPlayerPed(int) | 0x56E210 |
| FindPlayerVehicle(int, bool) | 0x56E0D0 |
| CPad::GetPad(int) | 0x53FB70 -> CPad::Pads 0xB73458, size 0x134 |
| pad: player controls off (word) | +0x10E |

Car fields: +0x14 matrix (+0x10 forward, +0x30 position), +0x44 move speed, +0x384 handling (+0xA0 steering lock, degrees),
+0x428 flags (0x20 handbrake), +0x494 front-wheel angle (rad, + = left), +0x49C gas, +0x4A0 brake,
+0x58C smoothed steering (-1..1, + = left). Angle = lock * PI/180 * s * |s|, as in Vice City.
