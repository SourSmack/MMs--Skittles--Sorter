# Use another board

I built and tested this project with an **ESP32 DevKit V1**, but the code is modular. The sorter itself never touches a pin. It only talks to small interfaces for motors, sensors and tasks, so you can move it to another board by changing the parts behind them.

You do not have to do that by hand. Copy the [prompt](#the-prompt) below into an AI coding assistant and let it do the work.

## How much work is it?

| Your board | What changes |
|---|---|
| **Another ESP32**, for example ESP32-S3 or ESP32-C3 | one file, [`main/HardwareConfig.hpp`](../main/HardwareConfig.hpp): the pins and the pulse generator |
| **Another board with FreeRTOS**, for example STM32 or Raspberry Pi Pico | also the classes that use the ESP32 drivers, and the build files |
| **Another operating system**, for example Zephyr | also tasks, event groups and mutexes in [InlineOS](https://github.com/SourSmack/InlineOS) |

The firmware builds for the ESP32-S3 and the ESP32-C3 after changing only that one file. It has not run on them. Nobody has tried the other rows yet.

**What the board needs:**

- a compiler with C++20
- FreeRTOS, or another system with tasks
- enough RAM: the stacks of the tasks alone take about 20 KB. An Arduino Uno with its 2 KB is too small.
- two pins that can make step pulses, and two more for the direction
- a serial port for the camera, or I²C for the colour sensor

## The prompt

Open the repository in an assistant that can read and change files, for example [Claude Code](https://claude.com/claude-code). Replace the first four lines in square brackets, then send everything:

```text
Port this candy sorter to another board.

My board: [exact name, for example "ESP32-S3-DevKitC-1" or "STM32 Nucleo-F446RE"]
My colour sensor: [camera, tcs34725 or own]
My stepper drivers: [for example 2 x DRV8825, full step]
My toolchain: [for example ESP-IDF, STM32CubeIDE, Pico SDK, or "choose for me"]

The project runs on an ESP32 DevKit V1 with ESP-IDF v6.0.2, FreeRTOS and C++20.
Before you change anything, read README.md, docs/other-boards.md,
main/HardwareConfig.hpp, main/ConceptsConfig.hpp, main/ColorSensorOption.hpp
and main/esp_app_main.cpp.

Do not change the logic. These files do not depend on the board:
- main/Sorter.hpp, main/Cups.hpp, main/Disks.hpp
- components/motorControl/include/Nema.hpp and moveStructures.hpp
- the maths in components/motorControl/ScurvePlanner.cpp (its header includes
  two FreeRTOS files, but uses nothing from them directly)
- components/sensors/include/PolledColorSensor.hpp

These parts depend on the board:
- main/HardwareConfig.hpp: pins, serial port, I2C port, pulse generator
- components/motorControl/FastAccelWrapper.*: step pulses (StepperConcept)
- components/sensors/Transoptor.*: slot sensor with an interrupt
  (ObstructionSensorConcept)
- the UART behind components/sensors/include/Camera.hpp: it comes from the
  AGUA-rt library, whose only driver is the one of ESP-IDF
  (SignallingSensorConcept)
- components/sensors/include/I2cRegisters.hpp: I2C (RegistersConcept)
- ESP_LOG messages, main/esp_app_main.cpp and the CMake files
- tasks, event groups and mutexes from the InlineOS library, which only has
  a version for FreeRTOS in ESP-IDF. Its stack sizes are in bytes.

Work in this order:
1. Tell me if the board can do it: C++20, tasks, at least 20 KB of RAM for
   the task stacks, two step outputs, and a UART or I2C. If it cannot, stop
   and suggest a similar board that can.
2. Choose the pins with the official documentation of my exact board. Avoid
   pins for boot, flash, PSRAM and USB, and pins that can only read. Check
   the voltage: say so if a level shifter is needed. Show me a wiring table
   (pin, goes to, why this pin) and wait until I confirm it.
3. If my board is another ESP32, change only main/HardwareConfig.hpp and use
   a STEP_GENERATOR that the chip has. The ESP32-C3, for example, has no
   MCPWM and needs DRIVER_RMT.
4. For any other board, write new classes that meet the same concepts, next
   to the old ones. Keep the ESP32 version working. The library
   FastAccelStepper also supports some other boards, check its README first.
   If a library has to be replaced, tell me why.
5. Keep these limits: a finite move() may return only when its last step
   pulses are in the queue, an endless move must stop within about 0.13 s
   after stop(), and the slot sensor must signal from its interrupt.
6. Leave MOTOR_TEST at 1, so that the first start only turns the top motor.
7. Build the firmware and run the tests in tests/. Fix what fails, but never
   change a test only to make it pass.

At the end give me: the changed files, the wiring table, the commands to
build and flash, and a list of what you could not test without the board.
If you are not sure about a pin or a register, look it up or ask me. Do not
guess.
```

> [!WARNING]
> Check the wiring table yourself before you switch on the 12 V. A wrong pin or 5 V on a 3.3 V input can destroy the board.

## After that

1. Do the [first run](../README.md#first-run) again: top motor first, then the sorter.
2. Update the pins in your wiring. The [diagram](../README.md#wiring) in the README shows the ESP32 DevKit V1.

The printed parts stay the same. The breadboard with your board must fit into the drawer, which takes up to 165 × 55 mm.

Did it work on your board? I would be happy about a pull request.
