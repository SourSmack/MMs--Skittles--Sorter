#pragma once

#include <cstdint>
#include "driver/gpio.h"
#include "driver/uart.h"
#include <FastAccelStepperEngine.h>

/**
 * Hardware of the sorter: pins, motors, stepper drivers and the camera link. Everything that has to
 * change when the wiring or a part changes is here - the rest of the program only uses these names.
 *
 * Board: ESP32 DevKit V1 ( the "Dxx" labels on the board are GPIOxx ).
 */
namespace Hardware {

/*-------------------------------- Stepper motors and drivers --------------------------------*/

/* JK42HS34-0404 ( 1.8° per full step , 0.4 A per phase ) , direct drive - no gear. */
constexpr uint16_t FULL_STEPS_PER_REV { 200 };

/* Pololu DRV8880 carrier. The step mode is set by WIRING, not by software - this constant must
 * match it: M0 = GND , M1 = GND ( or unconnected , pulled low ) -> full step -> 1.
 * Left unconnected M0 floats -> 1/8 step -> 8.
 * Also needed on the driver: SLEEP high , VREF ≈ 0.53 V ( 0.4 A = VREF / 1.32 ) , VMOT 6.5 - 45 V
 * with >= 47 µF across VMOT / GND. Rewire only with the power off. */
constexpr uint8_t MICROSTEPS { 1 };

/* Pulses per revolution of the shaft. Every distance and speed in the program ( moveBlock_t ,
 * CupsLayout ) is in these pulses - with microstepping all of them scale by MICROSTEPS. */
constexpr double STEPS_PER_REV { static_cast< double >( FULL_STEPS_PER_REV ) * MICROSTEPS };

/* FastAccelStepper's pulse generator. I2S fails on this chip ( "get i2s object failed" ) ,
 * MCPWM + PCNT handles up to 6 engines. */
constexpr FasDriver STEP_GENERATOR { DRIVER_MCPWM_PCNT };

/* STEP / DIR pins of one engine's driver. */
struct StepperPins
{
    gpio_num_t step ;
    gpio_num_t dir ;
};

/* Disks engine ( top ) - feeds the candies. */
constexpr StepperPins DISKS_ENGINE { GPIO_NUM_14 , GPIO_NUM_27 };

/* Slide engine ( bottom ) - turns the slide to the cups. GPIO12 is a strapping pin: if the ESP
 * doesn't boot with the driver powered, the driver's DIR input pulls it high. */
constexpr StepperPins SLIDE_ENGINE { GPIO_NUM_13 , GPIO_NUM_12 };

/*-------------------------------- Sensors --------------------------------*/

/* Camera ( PC running candy_color_detector.cpp ) through the DevKit's USB bridge - the same pins as the console:
 * after the camera UART starts the ESP's logs no longer reach the PC. */
constexpr uart_port_t CAMERA_UART { UART_NUM_1 };
constexpr gpio_num_t  CAMERA_RX   { GPIO_NUM_3 };
constexpr gpio_num_t  CAMERA_TX   { GPIO_NUM_1 };

/**
 * UART settings of the camera link: 115200 8N1 , no flow control ( as candy_color_detector.cpp ).
 */
inline uart_config_t cameraUartConfig()
{
    uart_config_t cfg {};
    cfg.baud_rate  = 115200;
    cfg.data_bits  = UART_DATA_8_BITS;
    cfg.parity     = UART_PARITY_DISABLE;
    cfg.stop_bits  = UART_STOP_BITS_1;
    cfg.flow_ctrl  = UART_HW_FLOWCTRL_DISABLE;
    cfg.source_clk = UART_SCLK_DEFAULT;
    return cfg;
}

/* Slide's transoptor - not connected yet , TransoptorStub stands in for it ( esp_app_main.cpp ).
 * Its pins must not collide with the engines.
constexpr gpio_num_t SLIDE_PHOTO_PIN   { GPIO_NUM_xx };
constexpr gpio_num_t SLIDE_EMITTER_PIN { GPIO_NUM_xx };
*/

} // namespace Hardware
