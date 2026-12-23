# Motor dimensions

Everything an adapter for another motor has to fit. Give this file to your AI assistant together with the [prompt](../docs/other-motors.md#the-prompt). All lengths are in millimetres.

I built the sorter with two NEMA 17 stepper motors (JK42HS34-0404, 1.8° per step, 5 mm shaft, 36.6 mm body). An adapter turns your motor into something with the same shape and the same shaft.

## The motor that the adapter replaces

| Dimension | Value |
|---|---|
| Body | 42.3 × 42.3 × 36.6 |
| Collar on top of the body | Ø 22 × 2, around the shaft |
| Shaft | Ø 5, in the middle, ends 24 above the body |
| Screw holes on top | 4 × M3, square of 31 × 31 |

The shaft goes into a clamp coupler: 25 long, Ø 13.8 outside, with a 5 mm bore that is 12.5 deep.

## Bottom motor: the carousel

It stands on `Base_plate`, inside the walls of `Lower_motor_mount`. Heights are measured from the floor it stands on.

| Dimension | Value |
|---|---|
| Space for the body | 42.8 × 42.8, make the adapter 42.2 × 42.2 |
| Height of the walls around it | 22.6 |
| Opening in one wall for the cable | 16 wide, from 7 left to 9 right of the middle when you look at it |
| Top of the body | 36.6 |
| Lower side of the carousel plate | 40.1, so keep everything except the shaft below 38.6 |
| Lower end of the coupler | 44.6 |
| Top end of the shaft | 60.6, at most 63 |
| Free radius above the walls | 23 on the side of the slot sensor (opposite the cable), 29 on the other sides |

**Movement:** it goes to six positions, 60° apart, from 0° to 300°. An error of 5° is fine. For the homing it has to turn slowly until the slot sensor reports the flag, then stop at once.

## Top motor: the discs

It hangs under `Upper_motor_plate`, shaft up. Heights are measured from the lower side of that plate, down is minus.

| Dimension | Value |
|---|---|
| Opening in `Main_holder` | 44.3 × 44.3 with cut corners (5.8) |
| Space below the plate | 42 |
| Screw holes in the plate | 4 × Ø 3, square of 31 × 31 |
| Hole in the plate for collar and coupler | Ø 29 |
| Thickness of the plate | 4 |
| Lower end of the coupler | +2.3 |
| Top end of the shaft | +24 |

**Movement:** it turns in one direction without an end, 18° at a time. An error of about 2° should be fine, but the errors must not add up. A normal servo cannot do this.

## Force

My motors are rated for about 0.26 N·m. The carousel only turns light cups and should need much less. The discs have to push candies. Do not go much weaker there.

## Printing

- Nozzle 0.4, layers 0.2. Walls at least 1.2 thick.
- Leave 0.2 to 0.3 of play on each side around the motor, and 0.15 around parts that turn.
- No overhangs above 45°, so that no supports are needed.
- The shaft should be metal, for example an M5 screw. A printed 5 mm shaft breaks between the layers.

## Your motor

Measure these, a cheap caliper is enough:

| Dimension | Example: SG90 servo | Yours |
|---|---|---|
| Body: length × width × height | 22.2 × 11.8 × 22.7 | |
| Mounting ears or screw holes: size, distance, height | 32.2 long, holes 27.8 apart, lower side 16 above the bottom | |
| Shaft: diameter, length, round, D-shaped or splined | 4.7, 3 long, splined | |
| Shaft: distance from the edges of the body | 5.9 from the short side, in the middle of the long one | |
| Top of the shaft above the bottom | 29.7 | |
| Where the cable comes out | short side far from the shaft, near the bottom | |
| How far it can turn | 180° | |
| Force (torque) | 0.18 N·m | |
| Voltage and signal | 5 V, servo pulses | |
