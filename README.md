<h1 align="center">M&M's and Skittles Sorter</h1>

<p align="center">
  A machine that sorts candy by colour, one piece at a time.<br>
  3D-printed, with two stepper motors and a webcam or a colour sensor.<br>
  I chose an ESP32 for it, but it is open to any development board.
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
  <a href="#three-ways-to-see-the-colour">Camera or sensor</a> ·
  <a href="#what-you-need">What you need</a> ·
  <a href="#print-the-parts">Print</a> ·
  <a href="#wiring">Wiring</a> ·
  <a href="#build-and-flash">Build</a> ·
  <a href="#other-boards">Other boards</a> ·
  <a href="#first-run">First run</a> ·
  <a href="#inside-the-code">Code</a>
</p>

Hello! I made this sorter for Skittles and M&M's. It was my first time with 3D printing, an ESP32 and an RTOS, and my first try at a proper code architecture. I chose an **ESP32 DevKit V1**, but the sorter does not depend on it: the sorting logic only talks to interfaces, so you can swap in [your own motors](#other-motors), [sensors](#three-ways-to-see-the-colour) or [any other development board that is big enough](#other-boards).

> [!NOTE]
> The project is still in development and has not sorted a whole bag on its own yet. Here is [what is still missing](#what-is-still-missing).

## How it works

Every candy goes through the same four steps:

1. **Fetch.** The discs turn 18°. One candy falls from the upper disc into the chamber.
2. **See.** A webcam or a colour sensor looks into the chamber and names the colour. You [choose which one](#three-ways-to-see-the-colour), the pictures here show the webcam.
3. **Aim.** The carousel turns until the matching cup is under the chute.
4. **Drop.** The discs turn another 18° and the candy falls into its cup.

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/images/section-still.webp">
    <img src="docs/images/section.webp" width="100%" alt="Animation of the sorting head, cut through the middle. The upper disc drops one candy onto the lower disc. After the camera has seen it, both discs turn and a hole in the lower disc lets the candy fall through the chute.">
  </picture>
</p>

**Why two discs?** Both have 10 holes and turn together, but the holes of the lower disc sit half a step further, so they never line up. When a hole of the upper disc is over the chamber, the lower disc closes the chamber from below. After 18° it is the other way round. In a quick turn no candy can fall straight through, so they normally come one by one.

There are six cups: red, orange, yellow, purple, green, and one for everything else.

### Start-up

Before the first candy the machine finds out where everything stands.

**1. Home.** The carousel turns until its flag blocks the light in the slot sensor. This is position 0, and all cups are counted from here.

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/images/homing-still.webp">
    <img src="docs/images/homing.webp" width="100%" alt="Animation of the carousel looking for its home position. It turns until an orange flag under the plate moves into the slot sensor and blocks the light. The signal drops and the motor stops.">
  </picture>
</p>

**2. Empty the chamber.** If a candy is still in there, it goes to its cup.

**3. Find the holes.** The discs start at a random angle, so the machine uses real candies to find out where the holes are:

| The discs turn | Until |
|---|---|
| without a pause, 36° per second | the camera or the sensor sees a candy in the chamber |
| 1.8° at a time | the candy falls out, so there is a hole right here |
| once, by a quick 25.2° | the next candy should lie in the chamber |

If the next candy is there, sorting begins. If not, the machine tries again, up to eight times.

**How fast must the camera or the sensor be?** At 36° per second a candy lies in the chamber for about half a second. In that time it has to be seen and the discs have to stop. In the simulation this always worked with up to 0.35 s in total. If the discs stop too late, the candy lands in whatever cup is under the chute, and the discs search again. After eight such candies the machine stops with an error.

**Why does the search not go slower?** In a slow turn the upper hole lets the candy go while the lower hole is still partly open. The candy then drops straight through both discs.

*All animations are rendered from the STL files in this repository. The candies are a physics simulation.*

### Three ways to see the colour

| | a) Camera | b) Colour sensor | c) Your own sensor |
|---|---|---|---|
| Sees the colour with | webcam and a PC | TCS34725 on the ESP32 | whatever you like |
| Needs a PC | always | only to flash | only to flash |
| What you do | start the [camera program](#camera-program) | wire it and [measure the colours](docs/battery-version.md#measure-the-colours) | write [two functions](docs/own-sensor.md) |
| Setting | `ColorSensor::camera` | `ColorSensor::tcs34725` | `ColorSensor::own` |
| State | the colours were tested with a real candy | the code builds and passes the tests, never tried with a real sensor | the template is ready |

You choose with one line in [`main/config/HardwareConfig.hpp`](main/config/HardwareConfig.hpp), then build and flash:

```cpp
constexpr ColorSensor COLOR_SENSOR { ColorSensor::camera };
```

The camera is the default. Below, everything that belongs to only one of the three is marked with **a**, **b** or **c**. The rest is the same for all. Without a PC (b and c) the machine can also run from a [battery](docs/battery-version.md).

## What you need

| Part | Pieces | Notes |
|---|:-:|---|
| ESP32 DevKit V1 | 1 | the board I used, [others work too](#other-boards) |
| NEMA 17 stepper motor | 2 | the motors I used, [others work too](#other-motors). 1.8° per step, 5 mm shaft, 36.6 mm body. Mine are JK42HS34-0404, rated for 0.4 A. |
| Stepper driver with STEP and DIR | 2 | tested with a [DRV8825](https://www.pololu.com/product/2133) and a [DRV8880](https://www.pololu.com/product/2971) |
| Electrolytic capacitor, 47 µF or more | 2 | one for each driver |
| 12 V power supply | 1 | for the motors. With b or c a [battery](docs/battery-version.md#battery) works too. |
| Clamp coupler, 5 to 6.8 mm | 2 | 25 mm long, 13.8 mm outer diameter |
| **a)** USB webcam | 1 | Mine is a Creative Live! Cam Chat HD. |
| **a)** White LED disc, 25.8 mm | 1 | lights up the chamber |
| **b)** TCS34725 board, about 21 × 21 mm | 1 | has its own LED, see [colour sensor](docs/battery-version.md#the-sensor-in-the-machine) |
| **c)** Your own sensor | 1 | see [your own sensor](docs/own-sensor.md) |
| Breadboard | 1 | up to 165 × 55 mm fits in the drawer |
| Slot sensor TCST1103 | 1 | finds the home position of the carousel, [not connected yet](#slot-sensor) |
| Resistor, 220 Ω | 1 | for the LED in the slot sensor |
| Screws and nuts | | see the [list](cad/README.md#hardware) |
| PLA filament | 1.2 kg | |
| PETG filament | 135 g | for the [three parts](cad/README.md#strong-parts-in-petg) that have to be strong |

You also need a PC to flash the firmware. With the camera (a) it has to run Linux and stay connected, because the [camera program](#camera-program) runs on it.

## Print the parts

<a href="cad/README.md"><img src="docs/images/exploded.webp" width="100%" alt="Exploded view of all printed parts: the enclosure, the sorting head, and the carousel with the base."></a>

All STL files are in [`cad/`](cad/README.md), together with print settings, a table of parts and the assembly steps. Print only one adapter: **A** for the camera or **B** for the colour sensor. For Bambu Lab printers there are [ready projects](cad/README.md#bambu-lab-printers). Printing takes about 85 hours.

Want to look around first? Open the [assembled model](cad/Assembled_view_only.stl) and turn it with your mouse.

### Other motors

I built it with two NEMA 17 motors, but any motor that is strong enough can take their place. It only needs a printed adapter that makes it fit. You don't have to draw it yourself: measure your motor, give the numbers to an AI together with the file [`cad/motor-dimensions.md`](cad/motor-dimensions.md), and it prepares the parts.

<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset="docs/images/other-motor-still.webp">
  <img src="docs/images/other-motor.webp" width="100%" alt="Animation in six steps with an SG90 servo: measure the motor, write the prompt, print the adapter, put it together, swap the motor, and the sorter runs.">
</picture>

The **[ready prompt](docs/other-motors.md#the-prompt)** and the SG90 example are in [use another motor](docs/other-motors.md). The example is a design, it was not printed yet.

## Wiring

The diagram shows the machine with the camera (a). For the colour sensor (b) use the [other diagram](docs/battery-version.md#wiring). Motors, drivers and slot sensor are the same. The pins are the ones of the ESP32 DevKit V1.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/wiring-dark.svg">
  <img src="docs/images/wiring-light.svg" width="100%" alt="Wiring diagram: ESP32, slot sensor, two stepper drivers, two motors, 12 V supply, PC and webcam. The table below lists the same connections.">
</picture>

| ESP32 pin | Goes to |
|---|---|
| D14 | STEP of the disc driver (top motor) |
| D27 | DIR of the disc driver |
| D13 | STEP of the carousel driver (bottom motor) |
| D12 | DIR of the carousel driver |
| D25 | 220 Ω, then **+** on the **E** side of the slot sensor (its LED) |
| D26 | **D** of the slot sensor |
| 3V3 | SLEEP of both drivers. On a DRV8825 also RESET. **+** on the **D** side of the slot sensor. |
| GND | GND of both drivers and of the 12 V supply, **E** of the slot sensor |
| USB | **a)** the PC, always. **b, c)** the PC, only to flash and to read the log |
| D21, D22 | **b)** SDA and SCL of the colour sensor. Give it 3.3 V. |

The firmware expects **full steps**. You set that with wires on the driver, and the current with its small potentiometer:

| | DRV8825 | DRV8880 |
|---|---|---|
| Full step | leave M0, M1 and M2 open | M0 to GND, leave M1 open |
| Current limit | 2 × VREF | VREF ÷ 1.32 |
| VREF to start with, for 0.4 A motors | 0.20 V | 0.53 V |
| Highest VREF for them in full step | 0.28 V | 0.75 V |

> [!WARNING]
> Never connect or disconnect a motor while its driver has power. It can destroy the driver.

### Slot sensor

The sensor is a small fork with an infrared LED (**E**) on one side and a phototransistor (**D**) on the other. The letters are printed on top. It goes into the tower on the lower motor mount, so that the flag under the carousel passes through the fork.

> [!NOTE]
> My sensor is ordered but not here yet. The pins D25 and D26 are free on the ESP32 and the firmware builds with them, but nobody has tried this on the machine. As long as it is missing, a stand-in called `TransoptorStub` tells the firmware that the carousel is home.

When you have the sensor, change two files:

```cpp
// main/config/HardwareConfig.hpp: replace the comment at the end of the sensor section
constexpr gpio_num_t SLIDE_PHOTO_PIN   { GPIO_NUM_26 };
constexpr gpio_num_t SLIDE_EMITTER_PIN { GPIO_NUM_25 };

// main/esp_app_main.cpp: use the real class instead of TransoptorStub ...
using SlideSensorType = Transoptor< FreeRTOSEventGroup , 1u << 0 >;
// ... and give it the pins in peripheralsCreation()
slideSensor.emplace( Hardware::SLIDE_PHOTO_PIN , Hardware::SLIDE_EMITTER_PIN );
```

To check the wiring, measure D26 against GND while the firmware runs: about 3 V with an open slot, about 0 V with a piece of card in it.

After the first homing put the red cup under the chute. The other cups follow in the order of the [table of cups](#change-the-cups). The motor stops when the front edge of the flag arrives, up to 3° before the middle. If the candies hit the rim of a cup, add the same small angle to every cup in the table.

## Build and flash

These steps are for the ESP32. For a different board see [other boards](#other-boards).

Install [ESP-IDF v6.0.2](https://docs.espressif.com/projects/esp-idf/en/v6.0.2/esp32/get-started/index.html) and open its terminal, so that `idf.py` works. The first build downloads all libraries.

Before you build, set `COLOR_SENSOR` in [`main/config/HardwareConfig.hpp`](main/config/HardwareConfig.hpp) to [your choice](#three-ways-to-see-the-colour). If you use the camera, leave it as it is.

```bash
git clone https://github.com/SourSmack/MMs--Skittles--Sorter.git
cd MMs--Skittles--Sorter

idf.py set-target esp32
idf.py build
idf.py -p /dev/ttyUSB0 -b 115200 flash
```

### Other boards

I chose an ESP32 DevKit V1, but the sorter is open to any development board. Everything that knows the board sits behind small interfaces, and the pins are in one file.

- **Another ESP32:** change the pins and the pulse generator in [`main/config/HardwareConfig.hpp`](main/config/HardwareConfig.hpp). The firmware builds this way for the ESP32-S3 and the ESP32-C3, but it has not run on them.
- **Any other board** with C++20, tasks and enough RAM: write new classes for the motor pulses, the sensors and the serial port. The sorter stays as it is.

You can let an AI assistant do it: copy the **[ready prompt](docs/other-boards.md#the-prompt)**, fill in your board and send it.

## Camera program

> [!NOTE]
> Only for **a) the camera**. With a sensor on the ESP32 skip this section: [measure the colours](docs/battery-version.md#measure-the-colours) for b, or write [your two functions](docs/own-sensor.md) for c.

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

**2. Switch to the sorter.** In [`main/esp_app_main.cpp`](main/esp_app_main.cpp) set `MOTOR_TEST` to `0`, then build and flash again.

**3. Set the carousel.** Skip this if the [slot sensor](#slot-sensor) is connected. With the 12 V off, turn the carousel by hand until the red cup is under the chute. The firmware counts all cups from there.

**4. Start.** Fill the funnel and switch on the 12 V. With the camera (a) also start the [camera program](#camera-program). Then press **EN** on the ESP32. The [start-up](#start-up) runs first: the discs turn until a candy is seen, then in small steps until it falls out. After that the sorting loop begins.

> [!TIP]
> With the camera (a), start with a few candies that are not purple. The camera program does not know purple and takes such a candy for an empty chamber. The start-up notices this and measures again, but it gives up after eight tries.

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

Pins, step mode and the serial port are in [`main/config/HardwareConfig.hpp`](main/config/HardwareConfig.hpp).

### Write your own camera program

This is still option a: any program that can write to a serial port can replace the one in `pc/`. For a sensor connected to the ESP32 itself see [your own sensor](docs/own-sensor.md).


- 115200 baud, 8N1, over the USB port of the ESP32
- one colour per line, ended with `\n`, at most 32 characters
- lower case, exactly as in the table of cups: `red`, `orange`, `yellow`, `purple`, `green`
- `unknown` when the chamber is empty, because the [start-up](#start-up) waits for it
- every other word goes to the sixth cup
- send the colour again for every camera frame. The ESP32 waits for three equal messages, and it stops when nothing comes for a second.

```mermaid
sequenceDiagram
    participant See as Camera or sensor
    participant ESP as ESP32
    participant Motors
    loop every candy
        ESP->>Motors: fetch: discs turn 18°
        See-->>ESP: yellow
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
| Flashing fails or stops half-way | With the camera (a), close the camera program first. It uses the same USB port. Use `-b 115200`. If it still fails, just try again. |
| The discs turn and never stop | No candy was seen. Check that the funnel is not empty and that `COLOR_SENSOR` is [what you built](#three-ways-to-see-the-colour). **a)** The green square of the [camera program](#camera-program) must show the candy. **b)** The colours must be [measured](docs/battery-version.md#measure-the-colours). |
| The discs turn, then everything stops | A candy is stuck, or the camera or sensor stopped answering or is [too slow](#start-up). **a)** The camera program was closed, or the start-up met too many purple candies. **b)** VIN, GND, SDA or SCL has no contact. Press **EN** to start again. |
| The carousel turns and never stops | Only with a real slot sensor: the flag does not block the light, or D25 or D26 has no contact. |
| No more log messages after the start | **a)** That is normal, the camera link takes over the USB port. With b and c the log goes on. |

## Inside the code

The sorter knows only interfaces, never a concrete motor or sensor. Each one is easy to replace, or to mock in a test. The interfaces are C++20 concepts, one file each in [`components/interfaces/`](components/interfaces).

```mermaid
flowchart LR
    Sorter -->|discs| E1[Nema]
    Sorter -->|carousel| E2[Nema]
    Sorter -->|colour| C[Camera, Tcs34725 or OwnColorSensor]
    Sorter -->|home position| Transoptor
    E1 --> P[ScurvePlanner]
    E1 --> S[FastAccelWrapper]
    E2 --> P2[ScurvePlanner]
    E2 --> S2[FastAccelWrapper]
```

| Interface | Job | Here |
|---|---|---|
| `EngineConcept` | moves a motor to a position | `Nema` |
| `PlannerConcept` | splits a move into smooth speed steps | `ScurvePlanner` |
| `StepperConcept` | makes the step pulses | `FastAccelWrapper` |
| `SignallingSensorConcept` | tells the colour of the candy | `Camera`, `PolledColorSensor` |
| `ColorReaderConcept` | reads one colour, for `PolledColorSensor` | `Tcs34725`, `OwnColorSensor` |
| `RegistersConcept` | reads and writes the registers of a sensor chip, for `Tcs34725` | `I2cRegisters` |
| `ObstructionSensorConcept` | finds the home position | `Transoptor` |
| `TaskConcept` | runs a task that can be stopped cleanly | `Mission` |
| `EventGroupConcept` | signals between tasks | `FreeRTOSEventGroup` |

```text
main/                     the start of the firmware: app_main and the table of cups
main/config/              the hardware: pins, motors, the choice of the colour sensor
                          and the code that creates it
components/dto/           plain data: a move, a cup, a colour, a message
components/model/         the machine: its cups, its discs, the status of the sorter
components/interfaces/    what a motor, a sensor or a task must be able to do
components/logic/         what the machine does: Sorter, Nema, ScurvePlanner,
                          PolledColorSensor
components/dal/           access to the hardware: FastAccelWrapper, Camera, Tcs34725,
                          Transoptor and the template for your own colour sensor
components/external/      downloads the libraries
tests/                    GoogleTest, runs on Linux without a board
pc/                       the camera program for the PC, only for option a
cad/                      STL files, Bambu Lab projects and the assembly guide
docs/                     pictures, the battery version, your own sensor, other motors
                          and other boards
```

`logic` never includes a file from `dal`, it only knows the `interfaces`. That is why another motor or sensor does not change it. `main` puts the parts together.

### Tests

The tests run on a Linux PC, no board needed. On Debian or Ubuntu install `libbsd-dev` first.

```bash
cd tests
idf.py --preview set-target linux
idf.py build
./build/tests.elf
```

## What is still missing

- [ ] **A test on the real machine.** The [start-up](#start-up) and the new sorting loop passed the software tests and a physics simulation with the printed parts, but they have not run on the machine yet.
- [ ] **Slot sensor.** It is ordered. The class and the printed parts are ready, see [Slot sensor](#slot-sensor). Until then you set the carousel by hand.
- [ ] **Purple with the camera.** The camera program knows red, orange, yellow, green, blue and brown, but not purple. It takes a purple candy for an empty chamber. The candy lands in the sixth cup, the purple cup stays empty, and the start-up has to measure again.
- [ ] **Colour sensor and battery.** The code for the TCS34725 is written from its datasheet, but nobody has connected a real one yet. Its colours have to be measured in the machine, see [battery version](docs/battery-version.md).

## Thanks

This project began on an STM32 NUCLEO-L476RG and later moved to the ESP32. It uses:

- [FastAccelStepper](https://github.com/gin66/FastAccelStepper) for the step pulses
- [s-curve-motion-planning](https://github.com/grotius-cnc/s-curve-motion-planning) for smooth moves
- [ETL](https://github.com/ETLCPP/etl) for containers without dynamic memory
- [AGUA-rt](https://github.com/SourSmack/AGUA-rt), my UART library
- [InlineOS](https://github.com/SourSmack/InlineOS), my thin layer over the operating system
