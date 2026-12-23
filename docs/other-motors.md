# Use another motor

I built the sorter with two **NEMA 17** stepper motors, but you can use any motor that is strong enough. It only needs an adapter that makes it fit into the place of the NEMA 17.

<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset="images/other-motor-still.webp">
  <img src="images/other-motor.webp" width="100%" alt="Animation in six steps with an SG90 servo: its body and shaft are measured, the numbers are typed into a prompt with the file motor-dimensions.md, the four parts of the adapter are printed and put together, the adapter takes the place of the NEMA 17, and the sorter runs.">
</picture>

You do not have to draw the adapter yourself:

1. **Measure your motor.** The [table](../cad/motor-dimensions.md#your-motor) tells you what to measure.
2. **Give the numbers to an AI** together with [`cad/motor-dimensions.md`](../cad/motor-dimensions.md). This file has all dimensions of the place where the motor goes.
3. **Print the adapter** and try it without power first.
4. **Change the firmware**, see [below](#the-firmware).

## Which motor fits where?

| Motor | Carousel (bottom) | Discs (top) |
|---|:-:|:-:|
| Stepper motor | yes | yes |
| Geared motor with an encoder | yes | yes |
| Servo that turns 180°, like the SG90 | yes, with 2:1 gears | no |
| Servo that turns 360° without an end | no, it does not know its position | no |

The carousel has to reach 300°. The discs turn on and on in one direction.

## The prompt

Attach [`cad/motor-dimensions.md`](../cad/motor-dimensions.md), or open the whole repository in an assistant like [Claude Code](https://claude.com/claude-code). Replace the lines in square brackets, then send everything:

```text
Draw a 3D-printed adapter so that my motor fits into this candy sorter.

My motor: [name, for example "SG90 servo"]
It replaces: [the carousel motor (bottom) or the disc motor (top)]
Body, length x width x height: [mm]
Mounting holes or ears: [size, distance, height, in mm]
Shaft: [diameter, length, round / D-shaped / splined]
Shaft position: [distance from the edges of the body, in mm]
Cable comes out: [where]
It can turn: [for example "180 degrees" or "without an end"]
Torque: [N·m, if you know it]

The file motor-dimensions.md has all dimensions of the sorter. Follow it
exactly. The original motor is a NEMA 17.

Work in this order:
1. Check if my motor can do the movement and has enough force. If it turns
   too little, add gears. If it cannot work, tell me and suggest a motor
   that can.
2. If a dimension is missing, ask me. Do not guess.
3. Design the adapter: the outside like the NEMA 17, a 5 mm metal shaft in
   the middle that ends at the same height, and a way out for the cable.
4. Write the design as a script (OpenSCAD or Python), with all my numbers as
   variables at the top, and export one STL file for each part. Each part
   must lie flat on the print bed and need no supports.
5. Check with the script: no part overlaps another one, gears turn freely,
   and the adapter fits into the space from the file. Show me the result.
6. Give me a list of screws and the steps to put it together.

Then tell me what has to change in the firmware for this motor.
```

> [!IMPORTANT]
> Print the adapter in PLA with little infill first and check that it fits. An AI can make mistakes with dimensions.

## Example: SG90 servo for the carousel

The adapter in the animation is real, you find it in [`cad/6_Example_SG90_adapter`](../cad/6_Example_SG90_adapter). An AI made it from the same dimensions. **It is a design on the computer: nobody has printed or tested it yet.**

An SG90 turns only 180°, so two gears (28 and 14 teeth) double it to 360°. All six cups are in reach.

| Part | Pieces |
|---|:-:|
| [`SG90_body`](../cad/6_Example_SG90_adapter/SG90_body_x1.stl), [`SG90_lid`](../cad/6_Example_SG90_adapter/SG90_lid_x1.stl), [`SG90_gear_28`](../cad/6_Example_SG90_adapter/SG90_gear_28_x1.stl), [`SG90_gear_14`](../cad/6_Example_SG90_adapter/SG90_gear_14_x1.stl) | 1 each |
| M5 × 35 screw with a hexagon head, it is the shaft | 1 |
| M3 × 12 countersunk screw, for the lid | 3 |
| The screws that come with the servo | 3 |

1. Pull the cable through the servo pocket and out of the window, then push the servo in and screw on its ears.
2. Press the big gear onto the shaft and hold it with the small screw.
3. Put the head of the M5 screw into the small gear and set both into the round hole.
4. Screw the lid on. The shaft must turn easily.
5. Turn the servo to its start position. Put the carousel on so that the flag reaches the slot sensor within the first 50°. The cups need the other 300°.

Measure your own SG90 first. The copies differ by a few tenths of a millimetre.

## The firmware

- **Another stepper motor:** set `FULL_STEPS_PER_REV` and `MICROSTEPS` in [`main/config/HardwareConfig.hpp`](../main/config/HardwareConfig.hpp). With gears, multiply the steps by the ratio.
- **Any other motor:** write a class that meets `EngineConcept` from [`components/interfaces/EngineConcept.hpp`](../components/interfaces/EngineConcept.hpp) and use it in [`main/esp_app_main.cpp`](../main/esp_app_main.cpp) in the place of `Nema`. The two motors can have different classes, and `Sorter` does not change. There is no class for servos in this repository yet.

You can add this to the prompt:

```text
Also write the firmware part. Read main/esp_app_main.cpp and these files
in components/: interfaces/EngineConcept.hpp, dto/MoveBlock.hpp,
model/CupsLayout.hpp, logic/Sorter.hpp and logic/Nema.hpp. Write a class for
my motor that meets EngineConcept. Put it into components/dal if it drives
the hardware itself. Do not change Sorter.
- moveTo() and moveToCup() get an absolute position in steps, move() a
  distance. Choose the steps per revolution so that they fit my motor.
- These calls return when the motor has arrived, or just before.
- move() with infinite steps is the homing: turn slowly until stop(). The
  place where it stops becomes position 0. If my motor cannot turn without
  an end, start at one end of its range.
Run the tests in tests/ and tell me what you could not test.
```
