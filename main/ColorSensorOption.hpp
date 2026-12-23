#pragma once

#include "Camera.hpp"
#include "EventGroup.hpp"
#include "HardwareConfig.hpp"
#include "I2cRegisters.hpp"
#include "Mission.hpp"
#include "Mutex.hpp"
#include "OwnColorSensor.hpp"
#include "PolledColorSensor.hpp"
#include "SynchEsp.hpp"
#include "Tcs34725.hpp"
#include "etl/optional.h"

/**
 * The three ways to see the colour of a candy. Each one gives the type of the sensor
 * ( SignallingSensorConcept ) and creates it with the settings from HardwareConfig.hpp. The one in
 * use is Hardware::COLOR_SENSOR.
 *
 * Example usage:
 * @code{c}
 * using SelectedColorSensor = ColorSensorOption< Hardware::COLOR_SENSOR > ;
 * etl::optional< SelectedColorSensor::type > sensor ;
 * SelectedColorSensor::create( sensor ) ;
 * @endcode
 */
template< Hardware::ColorSensor >
struct ColorSensorOption ;

/**
 * Behaviour bundle of the camera's UART. Only FromExecution differs from the default: it has
 * Camera's own bit `inputDetected`.
 */
struct CameraBehaviour : Sync::DefaultBehaviourBundle { using FromExecution = CameraFromExecutionEvent ; } ;

/* a) Webcam and the program in pc/ */
template<>
struct ColorSensorOption< Hardware::ColorSensor::camera > {
    using type = Camera< Sync::EspUart< CameraMessage , 32 , Sync::DefaultPlatformBundle , CameraBehaviour > > ;

    static void create( etl::optional< type > &sensor ){
        sensor.emplace( Hardware::cameraUartConfig() , Hardware::CAMERA_UART , Hardware::CAMERA_RX , Hardware::CAMERA_TX ) ;
    }
};

/**
 * Sensor read by the ESP32 itself.
 */
template< class Reader >
using EspColorSensor = PolledColorSensor< Reader , Mission< DefaultMissionPlatformBundle , DefaultMissionBehaviourBundle > , FreeRTOSEventGroup , FreeRTOSMutex > ;

/* b) TCS34725 on I2C */
template<>
struct ColorSensorOption< Hardware::ColorSensor::tcs34725 > {
    using type = EspColorSensor< Tcs34725< I2cRegisters > > ;

    static void create( etl::optional< type > &sensor ){
        sensor.emplace( Hardware::COLOR_REFERENCES , Hardware::COLOR_TOLERANCE ,
                        Hardware::TCS34725_PORT , Hardware::TCS34725_SDA , Hardware::TCS34725_SCL , Hardware::TCS34725_ADDRESS ) ;
    }
};

/* c) Your own sensor, see OwnColorSensor.hpp */
template<>
struct ColorSensorOption< Hardware::ColorSensor::own > {
    using type = EspColorSensor< OwnColorSensor > ;

    static void create( etl::optional< type > &sensor ) { sensor.emplace() ; }
};
