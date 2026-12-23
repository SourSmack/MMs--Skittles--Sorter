# Battery version: colour sensor instead of the camera

This version works without a PC. A TCS34725 colour sensor looks at the candy, and a battery feeds the motors and the ESP32.

> [!IMPORTANT]
> Nobody has built this version yet. The printed parts and the code exist, but the code was only tested without a real sensor, and the colours still have to be [measured](#measure-the-colours). The run times are calculated.

| | Camera version | Battery version |
|---|---|---|
| Sees the colour with | USB webcam and a program on the PC | TCS34725 on the ESP32 |
| Needs a PC | always | only to flash the firmware |
| Power | 12 V supply, USB from the PC | 15 V battery |
| Printed adapter | [A](../cad/README.md#what-to-print) | [B](../cad/README.md#adapter-b-colour-sensor) |
| Setting in the firmware | `ColorSensor::camera` | [`ColorSensor::tcs34725`](#switch-the-firmware) |

The motors, the drivers, the slot sensor and all other printed parts stay the same.

This is option **b** of the [three ways to see the colour](../README.md#three-ways-to-see-the-colour). The battery is not a must: the colour sensor works the same with the 12 V supply, and [your own sensor](own-sensor.md) can run from the battery too.

## The sensor in the machine

<img src="images/color-sensor.webp" width="100%" alt="Section of the sorting head with adapter B. The colour sensor board stands at an angle behind a window and looks at a yellow candy on the lower disc.">

Adapter B holds the board at an angle, about 2 cm from the candy, so the sensor looks straight at it. The white LED on the board lights the candy. You do not need the LED disc of the camera version.

1. Solder the wires to the board. They leave through the notch at the back of the adapter.
2. Slide the board into the two sloped rails from above, with the sensor towards the window.
3. Slide the lid on.
4. Push the adapter into the holder until it clicks. `Adapter_B_cover_plate` closes the rest of the opening in the upper shell.

The adapter fits boards of about 21 × 21 mm. Measure yours before you print.

## Parts

These replace the webcam, the LED disc, the PC and the 12 V supply:

| Part | Notes |
|---|---|
| TCS34725 board, about 21 × 21 mm | with a white LED and the pins VIN, GND, SDA and SCL |
| Battery, about 15 V | see [below](#battery) |
| Step-down converter to 5 V, 1 A | its input must take more than your full battery, so at least 20 V |
| Switch | between the battery and everything else |
| Fuse, 3 A | only for a pack of Li-ion cells, right at its plus |

## Wiring

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/wiring-battery-dark.svg">
  <img src="images/wiring-battery-light.svg" width="100%" alt="Wiring diagram of the battery version: ESP32, colour sensor, slot sensor, two stepper drivers, two motors, a 15 V battery and a 5 V converter. The table below lists the new connections.">
</picture>

New compared with the [camera version](../README.md#wiring):

| From | To |
|---|---|
| ESP32 3V3 | VIN of the colour sensor |
| ESP32 GND | GND of the colour sensor |
| ESP32 D21 | SDA |
| ESP32 D22 | SCL |
| Battery + | VMOT of both drivers and the input of the 5 V converter |
| Battery − | GND of everything |
| 5 V converter | VIN of the ESP32 |

- Give the sensor 3.3 V, not 5 V. On many boards SDA and SCL are pulled up to VIN, and the pins of the ESP32 only take 3.3 V.
- Set the converter to 5 V **before** you connect the ESP32.
- Switch the battery off before you plug in USB. Not every ESP32 board keeps the two supplies apart.
- You can change D21 and D22 in [`main/config/HardwareConfig.hpp`](../main/config/HardwareConfig.hpp).

## Battery

The motors in the [parts list](../README.md#what-you-need) have 30 Ω coils. To push 0.4 A through such a coil you need 12 V, and a battery loses voltage while it empties. That is why 15 V is a better choice than 12 V. The drivers keep the current at the limit you set, so the higher voltage does not hurt the motors.

| Battery | Good | Watch out |
|---|---|---|
| **USB-C power bank with a 15 V trigger board** | Safe, and it charges itself. Best for a first build. | The power bank must list 15 V on its label. Many small ones stop at 9 or 12 V. |
| **4 Li-ion cells in series (4S)** | Small and strong, 12 to 16.8 V | Needs a protection board (BMS), a fuse and a 4S charger. |
| 3 Li-ion cells in series (3S) | 9 to 12.6 V | The motors get weaker as it empties. |

> [!WARNING]
> Never use Li-ion cells without a protection board, and never charge them without someone in the room. A short circuit can start a fire.

**How long does it run?** With VREF at 0.20 V on a DRV8825, each motor takes about 5 W. Together with the ESP32 that is about 11 W. The motors take this power also when they stand still, because the drivers hold them.

| Battery | Energy | Run time |
|---|---|---|
| Power bank, 10 000 mAh | 37 Wh | about 2.5 hours |
| 4S pack, 2500 mAh | 36 Wh | about 2.5 hours |

Use capacitors for at least 25 V at the drivers, or 35 V with a 4S pack.

## Switch the firmware

In [`main/config/HardwareConfig.hpp`](../main/config/HardwareConfig.hpp) choose the sensor, and in [`main/esp_app_main.cpp`](../main/esp_app_main.cpp) set `MOTOR_TEST` to `0`:

```cpp
constexpr ColorSensor COLOR_SENSOR { ColorSensor::tcs34725 };
```

Then build and flash. The camera program is not needed any more, and it must be closed because it uses the same USB port.

## Measure the colours

The sensor does not know your candies yet. As long as the table is empty, every candy is `unknown` and the discs search without end.

1. Switch the battery (or the 12 V) **off** and power the ESP32 over USB. The motors stay still this way.
2. With the [slot sensor](../README.md#slot-sensor) connected, turn the carousel by hand until its flag is in the sensor. Before that the firmware does not read the colour.
3. Open the log with `idf.py -p /dev/ttyUSB0 monitor`. Once a second it shows a line like this:

   ```text
   TCS34725: red 512 , green 301 , blue 187 -> unknown ( brightness 8120 of 21504 )
   ```

4. Close the machine as for sorting. Write down the three numbers for the empty chamber, then for one candy of each colour. The numbers above are only an example.
5. Put them into `COLOR_REFERENCES` in [`main/config/HardwareConfig.hpp`](../main/config/HardwareConfig.hpp). The first row, `unknown`, is the empty chamber. A row with zeros is ignored.
6. Build, flash and put the candies in again. Now the log must show the right names. You can ignore the error messages in between: the start-up gives up because the motors have no power.

If something is off:

| What you see | What to do |
|---|---|
| `no answer` in the log | Check VIN, GND, SDA and SCL. |
| The brightness is at the end of its range | Lower the gain in [`Tcs34725.hpp`](../components/dal/Tcs34725.hpp). |
| A candy is often `unknown` | Raise `COLOR_TOLERANCE` a little. |
| The empty chamber gets a colour | Lower `COLOR_TOLERANCE`. Turn the discs by hand and check the empty chamber again with a hole under the sensor. |

The sensor measures for about 50 ms ([datasheet](https://cdn-shop.adafruit.com/datasheets/TCS34725.pdf)). Only the shares of red, green and blue count, not the brightness.
