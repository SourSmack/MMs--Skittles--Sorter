#pragma once

#include <concepts>

/**
 * Sensor that can be turned on, read and listened to, see Transoptor. The type of a
 * sample is up to the sensor.
 */
template< class T > 
concept SensorConcept =     
                    requires( T Sensor , const T ConstSensor ) {

    { Sensor.turnOn()}              -> std::same_as< bool > ;
    { Sensor.turnOff()}             -> std::same_as< bool > ;
    ConstSensor.getSample() ;
    { Sensor.stopListeningIT()}     -> std::same_as< bool >   ;
    { Sensor.listenIT()}            -> std::same_as< bool >   ;
};
