<h1 align="center">M&M's and Skittles Sorter</h1>

<p align="center">
  An ESP32 machine that sorts candy by colour, one piece at a time.<br>
  3D-printed, with two stepper motors and a webcam.
</p>

<p align="center">
  <img alt="Status: in development" src="https://img.shields.io/badge/status-in%20development-f0883e">
  <img alt="ESP-IDF 6.0.2" src="https://img.shields.io/badge/ESP--IDF-6.0.2-E7352C?logo=espressif&logoColor=white">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white">
  <img alt="30 STL files" src="https://img.shields.io/badge/3D%20parts-30%20STL%20files-7a3aa8">
</p>

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/images/hero-still.webp">
    <img src="docs/images/hero.webp" width="100%" alt="Animation of the sorter with its front cut open. A candy drops from the funnel in front of the camera, the camera sees its colour, the carousel turns the matching cup under the chute and the candy falls in.">
  </picture>
</p>

<p align="center">
  <a href="#how-it-works">How it works</a> ·
  <a href="#what-you-need">What you need</a> ·
  <a href="#print-the-parts">Print</a> ·
  <a href="#wiring">Wiring</a> ·
  <a href="#build-and-flash">Build and flash</a> ·
  <a href="#camera-program">Camera program</a> ·
  <a href="#first-run">First run</a> ·
  <a href="#inside-the-code">Code</a>
</p>

Hello! I made this sorter for Skittles and M&M's. It was my first time with 3D printing, an ESP32 and an RTOS, and my first try at a proper code architecture. The sorting logic only talks to interfaces, so you can swap in your own motors, sensors or even another board.

> [!NOTE]
> The project is still in development and does not sort reliably yet. Here is [what is still missing](#what-is-still-missing).

## How it works

Every candy goes through the same four steps:

1. **Fetch.** The discs turn 18°. One candy falls from the upper disc into the chamber.
2. **See.** The webcam looks into the chamber. A program on the PC names the colour and sends it to the ESP32.
3. **Aim.** The carousel turns until the matching cup is under the chute.
4. **Drop.** The discs turn another 18° and the candy falls into its cup.

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/images/section-still.webp">
    <img src="docs/images/section.webp" width="100%" alt="Animation of the sorting head, cut through the middle. The upper disc drops one candy onto the lower disc. After the camera has seen it, both discs turn and a hole in the lower disc lets the candy fall through the chute.">
  </picture>
</p>

**Why two discs?** Both have 10 holes and turn together, but the holes of the lower disc sit half a step further, so they never line up. When a hole of the upper disc is over the chamber, the lower disc closes the chamber from below. After 18° it is the other way round. No candy can fall straight through, so they normally come one by one.

There are six cups: red, orange, yellow, purple, green, and one for everything else.

*Both animations are rendered from the STL files in this repository. The candies are a physics simulation.*

## What you need

| Part | Pieces | Notes |
|---|:-:|---|
| ESP32 DevKit V1 | 1 | |
| NEMA 17 stepper motor | 2 | 1.8° per step, 5 mm shaft, 36.6 mm body. Mine are JK42HS34-0404, rated for 0.4 A. |
| Stepper driver with STEP and DIR | 2 | tested with a [DRV8825](https://www.pololu.com/product/2133) and a [DRV8880](https://www.pololu.com/product/2971) |
| Electrolytic capacitor, 47 µF or more | 2 | one for each driver |
| 12 V power supply | 1 | for the motors |
| Clamp coupler, 5 to 6.8 mm | 2 | 25 mm long, 13.8 mm outer diameter |
| USB webcam | 1 | Mine is a Creative Live! Cam Chat HD. |
| White LED disc, 25.8 mm | 1 | lights up the chamber |
| Breadboard | 1 | up to 165 × 55 mm fits in the drawer |
| Slot sensor | 1 | finds the home position of the carousel, [not used yet](#what-is-still-missing) |
| Screws and nuts | | see the [list](cad/README.md#hardware) |
| PLA filament | 1.2 kg | |
| PETG filament | 125 g | for the [two parts](cad/README.md#strong-parts-in-petg) that have to be strong |

You also need a PC with Linux. It runs the [camera program](#camera-program).

## Print the parts

<a href="cad/README.md"><img src="docs/images/exploded.webp" width="100%" alt="Exploded view of all printed parts: the enclosure, the sorting head, and the carousel with the base."></a>

All STL files are in [`cad/`](cad/README.md), together with print settings, a table of parts and the assembly steps. For Bambu Lab printers there are [ready projects](cad/README.md#bambu-lab-printers). Printing takes about 85 hours.

Want to look around first? Open the [assembled model](cad/Assembled_view_only.stl) and turn it with your mouse.

## Wiring

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/wiring-dark.svg">
  <img src="docs/images/wiring-light.svg" width="100%" alt="Wiring diagram: ESP32, two stepper drivers, two motors, 12 V supply, PC and webcam. The table below lists the same connections.">
</picture>

| ESP32 pin | Goes to |
|---|---|
| D14 | STEP of the disc driver (top motor) |
| D27 | DIR of the disc driver |
| D13 | STEP of the carousel driver (bottom motor) |
| D12 | DIR of the carousel driver |
| 3V3 | SLEEP of both drivers. On a DRV8825 also RESET. |
| GND | GND of both drivers and of the 12 V supply |
| USB | the PC |

The firmware expects **full steps**. You set that with wires on the driver, and the current with its small potentiometer:

| | DRV8825 | DRV8880 |
|---|---|---|
| Full step | leave M0, M1 and M2 open | M0 to GND, leave M1 open |
| Current limit | 2 × VREF | VREF ÷ 1.32 |
| VREF to start with, for 0.4 A motors | 0.20 V | 0.53 V |
| Highest VREF for them in full step | 0.28 V | 0.75 V |

> [!WARNING]
> Never connect or disconnect a motor while its driver has power. It can destroy the driver.

## Build and flash

Install [ESP-IDF v6.0.2](https://docs.espressif.com/projects/esp-idf/en/v6.0.2/esp32/get-started/index.html) and open its terminal, so that `idf.py` works. The first build downloads all libraries.

```bash
git clone https://github.com/SourSmack/MMs--Skittles--Sorter--ESP32.git
cd MMs--Skittles--Sorter--ESP32

idf.py set-target esp32
idf.py build
idf.py -p /dev/ttyUSB0 -b 115200 flash
```

## Camera program

The program in [`pc/`](pc) looks at a small square of the camera picture, finds the main colour in it and sends its name to the ESP32. It needs CMake and OpenCV:

```bash
sudo apt install cmake g++ libopencv-dev

cmake -S pc -B pc/build
cmake --build pc/build
./pc/build/candy_color_detector /dev/video0 /dev/ttyUSB0
```

The first path is the webcam, the second one the ESP32. Press `q` in the preview window to quit.

The green square in the preview must show only the candy, without the walls or the lamp. You can move it with `CANDY_ROI` in [`pc/candy_color_detector.cpp`](pc/candy_color_detector.cpp). The colour ranges are in the same file, in `colors_scope`.

## First run

**1. Test the top motor.** The firmware starts in a test mode: only the top motor turns, once around in about two seconds. If it runs smoothly, the wiring and the driver are fine.

**2. Switch to the sorter.** Change two files, then build and flash again:

- In [`main/esp_app_main.cpp`](main/esp_app_main.cpp) set `MOTOR_TEST` to `0`.
- In [`main/Sorter.hpp`](main/Sorter.hpp) set both `fetchCandy` and `flushCandy` to `10`. Ten full steps are the 18° that the discs need.

**3. Set the carousel.** With the 12 V off, turn the carousel by hand until the red cup is under the chute. The firmware counts all cups from there.

**4. Start.** Fill the funnel, switch on the 12 V and start the [camera program](#camera-program). Then press **EN** on the ESP32. The discs turn until the first message from the PC arrives, and the sorting loop begins.

> [!IMPORTANT]
> Expect candies in the wrong cup for now. The sorter reads the colour too early and the discs do not know their angle yet. Both are on the list of [what is still missing](#what-is-still-missing).

### Change the cups

The cups are a small table in [`main/esp_app_main.cpp`](main/esp_app_main.cpp). The angles count from the start position:

```cpp
constexpr CupsLayout cupsLayout {
    .stepsPerRevolution = Hardware::STEPS_PER_REV ,
    .cups = {{ { "red"    , 0   } ,
               { "orange" , 60  } ,
               { "yellow" , 120 } ,
               { "purple" , 180 } ,
               { "green"  , 240 } }} ,
    .unknownDegrees = 300 ,
};
```

Pins, step mode and the serial port are in [`main/HardwareConfig.hpp`](main/HardwareConfig.hpp).

### Write your own camera program

Any program that can write to a serial port can replace the one in `pc/`:

- 115200 baud, 8N1, over the USB port of the ESP32
- one colour per line, ended with `\n`, at most 32 characters
- lower case, exactly as in the table of cups: `red`, `orange`, `yellow`, `purple`, `green`
- every other word goes to the sixth cup
- send the colour again for every camera frame, because the ESP32 always uses the newest one

```mermaid
sequenceDiagram
    participant PC as PC with webcam
    participant ESP as ESP32
    participant Motors
    loop every candy
        ESP->>Motors: fetch: discs turn 18°
        PC-->>ESP: yellow
        ESP->>Motors: aim: carousel to the yellow cup
        ESP->>Motors: drop: discs turn 18°
    end
```

## Troubleshooting

If something does not work, start here:

| What you see | What to check |
|---|---|
| The motor hums or shakes back and forth, but does not turn | The motor wires are in the wrong order. Find the two coils with a multimeter: two wires of one coil show about 30 Ω on my motors. One coil goes to A1 and A2, the other to B1 and B2. |
| The motor does nothing at all | SLEEP needs 3.3 V, on a DRV8825 RESET too. Then check VREF and the 12 V. |
| One full turn comes out as 45° | On a DRV8880 an open M0 means 1/8 steps. Connect it to GND. |
| The motor is too weak to push the candies | Raise VREF a little, but not above the limit in the [wiring table](#wiring). A lower speed also gives more force. |
| The motor stalls when it goes faster | Mine ran at 1200 steps/s without load and stalled at 1500. |
| The ESP32 does not start while the drivers have power | D12 has to be low during start-up. Check that the driver does not pull it up. |
| Flashing fails or stops half-way | Close the camera program, it uses the same USB port. Use `-b 115200`. If it still fails, just try again. |
| No more log messages after the start | That is normal. The camera link takes over the USB port. |

## Inside the code

The sorter knows only C++20 concepts, never a concrete motor or sensor. Each one is easy to replace, or to mock in a test.

```mermaid
flowchart LR
    Sorter -->|discs| E1[Nema]
    Sorter -->|carousel| E2[Nema]
    Sorter -->|colour| Camera
    Sorter -->|home position| Transoptor
    E1 --> P[ScurvePlanner]
    E1 --> S[FastAccelWrapper]
    E2 --> P2[ScurvePlanner]
    E2 --> S2[FastAccelWrapper]
```

| Concept | Job | Here |
|---|---|---|
| `EngineConcept` | moves a motor to a position | `Nema` |
| `PlannerConcept` | splits a move into smooth speed steps | `ScurvePlanner` |
| `StepperConcept` | makes the step pulses | `FastAccelWrapper` |
| `SignallingSensorConcept` | tells the colour of the candy | `Camera` |
| `ObstructionSensorConcept` | finds the home position | `Transoptor` |
| `TaskConcept` | runs a task that can be stopped cleanly | `Mission` |
| `EventGroupConcept` | signals between tasks | `FreeRTOSEventGroup` |

```text
main/                     ESP32 firmware: the sorter, its cups, pins and app_main
components/motorControl/  Nema, ScurvePlanner, FastAccelWrapper
components/sensors/       Camera, Transoptor
components/external/      downloads the libraries
tests/                    GoogleTest, runs on Linux without a board
pc/                       the camera program for the PC
cad/                      STL files, Bambu Lab projects and the assembly guide
docs/                     pictures for this page
```

### Tests

The tests run on a Linux PC, no board needed. On Debian or Ubuntu install `libbsd-dev` first.

```bash
cd tests
idf.py --preview set-target linux
idf.py build
./build/tests.elf
```

## What is still missing

- [ ] **Waiting.** The sorter does not wait until a motor has stopped and a new camera picture has arrived. It reads the colour while the candy is still on its way.
- [ ] **Home position.** The printed parts have a place for the slot sensor and the `Transoptor` class is written, but the sensor is not connected. Until then you set the carousel by hand.
- [ ] **Angle of the discs.** They stop wherever they are when the first camera message arrives. Sorting needs a hole of the lower disc exactly over the chute.
- [ ] **Disc steps.** `fetchCandy` and `flushCandy` still have test values, see [First run](#first-run).
- [ ] **Purple.** The camera program knows red, orange, yellow, green, blue and brown, but not purple. The purple cup stays empty.
- [ ] **Colour sensor.** Adapter B holds a TCS34725, but there is no driver for it.

## Thanks

This project began on an STM32 NUCLEO-L476RG and later moved to the ESP32. It uses:

- [FastAccelStepper](https://github.com/gin66/FastAccelStepper) for the step pulses
- [s-curve-motion-planning](https://github.com/grotius-cnc/s-curve-motion-planning) for smooth moves
- [ETL](https://github.com/ETLCPP/etl) for containers without dynamic memory
- [AGUA-rt](https://github.com/SourSmack/AGUA-rt), my UART library
- [InlineOS](https://github.com/SourSmack/InlineOS), my thin layer over the operating system
