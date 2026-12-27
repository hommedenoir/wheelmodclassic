# GTA Vice City 1.0 - what the mod uses (read from gta-vc.exe, Dec 2026)

Checked on the original disc exe (SecuROM: `.cms_t`/`.cms_d` sections, 4,103,635 bytes, 17 March 2003).
SecuROM guards start-up and keeps its own code in its sections; the game code in `.text` is plain on disk.
The patcher sees SecuROM and uses loader mode (dinput8.dll); the exe is never edited. Same design as GTA III.

| What | Address / offset | How it was confirmed |
|---|---|---|
| FindPlayerPed | 0x4BC120 | `Players[PlayerInFocus (0xA10AFB)].m_pPed`, Players at 0x94AD28, 0x170 bytes each |
| FindPlayerVehicle | 0x4BC1E0 | ped+0x3AC = in vehicle, ped+0x3A8 = vehicle |
| FindPlayerCoors | ~0x4BC030 | vehicle/ped + 0x34 |
| CPad::GetPad / Pads | 0x4AB060 / 0x7DBCB0 | pad size 0x114; pad+0xF0 (word) = player controls disabled, pad+0xEC = mode |
| CPad::GetSteeringLeftRight | 0x4AAFD0 | returns 0 if controls disabled; LeftStickX vs DPadRight-DPadLeft |
| CPad::GetHandBrake | 0x4AA9B0 | result sets car+0x1F9 bit 0x20 |
| CAutomobile::ProcessControlInputs | 0x588DE0, vtable slot 0x69ADD8 | only reference is the vtable; same prologue as GTA III |
| car+0x14 / 0x34 / 0x70 | forward vector / position / move speed | start of the function: speed . forward |
| car+0x120 | handling | handling+0xA0 = steering lock in degrees |
| car+0x298 | steering (smoothed, -1..1, + = left) | |
| car+0x1EC | front-wheel angle (rad) | = PI/180 * lock * s * abs(s)  (steering curve, unlike GTA III) |
| car+0x1F0 / 0x1F4 | gas (-1..1) / brake (0..1) | |
| car+0x1F9 bit 0x20 | handbrake on | |

The mod writes the angle directly (linear wheel) and sets the steering value to sign*sqrt(abs) so the game's
own view of it stays consistent. Bikes, boats and helicopters have their own control functions (later).
