# GTA III 1.0 - what the mod uses (read from gta3.exe, Dec 2026)

Checked against the 1.0 code: the disc exe (SafeDisc 2, `stxt371`/`stxt774` sections, 3,382,235 bytes)
has the same `.text` size (0x1E2238) and layout; its code is identical once SafeDisc has decrypted it.
Version check: bytes `55 89 E5 53` at 0x5C1E70 (1.0).

| What | Address / offset | How it was confirmed |
|---|---|---|
| FindPlayerPed | 0x4A1150 | `Players[CWorld::PlayerInFocus].m_pPed`: 0x9412F0 + 0x4F*4*index |
| FindPlayerVehicle | 0x4A10C0 | ped+0x314 = in vehicle, ped+0x310 = vehicle |
| CPad::GetPad / Pads | 0x492F60 / 0x6F0360 | pad size 0xFC; pad+0xDF = player controls disabled, pad+0xD4 = mode |
| CPad::GetSteeringLeftRight | 0x492F70 | LeftStickX vs DPadRight-DPadLeft |
| CPad::GetAccelerate / GetBrake | 0x4935A0 / 0x493780 | called right before gas/brake are computed |
| CAutomobile::ProcessControlInputs | 0x53B660, vtable slot 0x600C64 | no direct calls; only reference is the vtable |
| car+0x14 | forward vector | used with move speed at the start of the function |
| car+0x34 | position | FindPlayerCoors copies vehicle+0x34 |
| car+0x78 | move speed | FindPlayerSpeed returns vehicle+0x78 |
| car+0x128 | handling | handling+0xA0 = steering lock in degrees |
| car+0x280 | steering (smoothed, -1..1, + = left) | ratio += (-stickX/128 - ratio) * 0.2 * timestep |
| car+0x1E8 | front-wheel angle (rad) | = PI * lock/180 * steering |
| car+0x1EC / 0x1F0 | gas (-1..1) / brake (0..1) | from (brake-accel)/255 split by direction |
| car+0x1F5 bit 0x20 | handbrake on | set together with brake=1 when controls are disabled |

Hook: the vtable slot gets our stub, which calls the game's function first and then writes the wheel's
steering, gas, brake and handbrake. GTA III keeps shifting by itself (no paddle gearbox for III).
Reverse without a gearbox: brake while stopped or rolling back = gas negative, like the game's own logic.

The game reads controllers through DINPUT8.dll (import), so loader mode (dinput8.dll) works for the disc
exe, and `IDirectInput8::EnumDevices` is wrapped to keep the wheel away from the game's own pad code.
SilentPatch uses ddraw.dll, so the two don't collide.
