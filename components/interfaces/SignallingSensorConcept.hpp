#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include "EventGroupConcept.hpp"
#include "SensorConcept.hpp"

/**
 * Sensor signalling its input in its own event group, with `inputDetectedBit` in eventGroup(), see
 * Camera. Its sample is a text message ( T::message_t ): value().text holds writtenBytes()
 * characters. `transferFailedBit` in eventGroup() means the sensor gave up receiving after its
 * own retries.
 */
template< class T >
concept SignallingSensorConcept =
                    SensorConcept< T > &&
                    EventGroupConcept< typename T::eventGroup_t > &&
                    requires( T Sensor , const T ConstSensor , const typename T::message_t message ) {

    { Sensor.eventGroup() }         -> std::same_as< typename T::eventGroup_t& > ;
    { T::inputDetectedBit }         -> std::convertible_to< uint32_t > ;
    { ConstSensor.getSample() }     -> std::same_as< typename T::message_t > ;
    { +message.value().text }       -> std::same_as< const char* > ;
    { message.writtenBytes() }      -> std::convertible_to< size_t > ;
    { T::transferFailedBit }        -> std::convertible_to< uint32_t > ;
};
