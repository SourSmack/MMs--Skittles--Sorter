# Your own colour sensor

This is option **c** of the [three ways to see the colour](../README.md#three-ways-to-see-the-colour). You can use any sensor that tells the colours of the candies apart. You write two short functions. The rest is done: the task that calls them, the messages to the sorter, and the stop when the sensor fails.

> [!NOTE]
> The code around your functions passes the software tests, but it has not run on the machine yet.

## 1. Fill in the template

Open [`components/dal/OwnColorSensor.hpp`](../components/dal/OwnColorSensor.hpp):

| Part | What it does |
|---|---|
| `PERIOD_MS` | time between two readings, best 60 ms or less |
| `turnOn()` | sets up your pins and your sensor. Return `false` if it does not work. |
| `readColor()` | returns the colour of the candy in the chamber |

`readColor()` returns one of these:

| Return | When |
|---|---|
| `"red"`, `"orange"`, `"yellow"`, `"purple"`, `"green"` | the sensor sees this candy. The names must match the [table of cups](../README.md#change-the-cups). |
| `"unknown"` | the chamber is empty. The [start-up](../README.md#start-up) needs this. |
| any other word, up to 16 letters | the candy goes to the sixth cup |
| `etl::nullopt` | the reading failed. After three failures in a row the machine stops. |

This example has a sensor module with one digital output for red and one for green:

```cpp
#include "driver/gpio.h"

class OwnColorSensor
{
public:
    static constexpr uint32_t PERIOD_MS { 50 } ;

    bool turnOn(){
        return gpio_set_direction( GPIO_NUM_32 , GPIO_MODE_INPUT ) == ESP_OK &&
               gpio_set_direction( GPIO_NUM_33 , GPIO_MODE_INPUT ) == ESP_OK ;
    }

    etl::optional< etl::string_view > readColor(){
        if ( gpio_get_level( GPIO_NUM_32 ) ) return etl::string_view { "red" } ;
        if ( gpio_get_level( GPIO_NUM_33 ) ) return etl::string_view { "green" } ;
        return etl::string_view { "unknown" } ;
    }
};
```

Does your sensor use I²C? [`I2cRegisters`](../components/dal/I2cRegisters.hpp) reads and writes its registers, and [`Tcs34725`](../components/dal/Tcs34725.hpp) is a complete example.

## 2. Choose it

In [`main/config/HardwareConfig.hpp`](../main/config/HardwareConfig.hpp):

```cpp
constexpr ColorSensor COLOR_SENSOR { ColorSensor::own };
```

Then build and flash.

## 3. Check it

- **Speed:** from the moment a candy falls in, your sensor and the motor have about 0.35 s together. That is why slow sensors do not work well, see [start-up](../README.md#start-up).
- **Empty chamber:** the discs move under your sensor during the search. It must say `"unknown"` as long as there is no candy, also when a hole passes by.
- **Holder:** adapters A and B are made for a webcam and for a TCS34725 board, see [what to print](../cad/README.md#what-to-print). Another sensor may need its own adapter and its own light.
- **Pins:** D12, D13, D14, D25, D26 and D27 are taken by the motors and the slot sensor. D34 to D39 can only read.

## Sensors on another computer

If the colour comes from another computer, for example a Raspberry Pi, you do not need any of this. Leave the camera option on and send the names over the serial port, see [Write your own camera program](../README.md#write-your-own-camera-program).
