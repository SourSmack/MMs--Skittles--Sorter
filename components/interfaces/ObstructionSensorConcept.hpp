#pragma once

#include <concepts>
#include <cstdint>
#include "EventGroupConcept.hpp"
#include "SensorConcept.hpp"

/**
 * Sensor signalling an obstruction in its own event group, with `obstructionDetected` in
 * eventGroup(), see Transoptor.
 */
template< class T >
concept ObstructionSensorConcept =
                    SensorConcept< T > &&
                    EventGroupConcept< typename T::eventGroup_t > &&
                    requires( T Sensor ) {

    { Sensor.eventGroup() }         -> std::same_as< typename T::eventGroup_t& > ;
    { T::obstructionDetected }      -> std::convertible_to< uint32_t > ;
};
