#pragma once

#include <concepts>
#include <cstdint>
#include "etl/optional.h"
#include "etl/string_view.h"

/**
 * Simple colour sensor read by the board itself: PolledColorSensor calls readColor() every PERIOD_MS and
 * makes a SignallingSensorConcept of it. The names are the ones of CupsLayout, "unknown" is an empty
 * chamber and etl::nullopt a failed reading. See OwnColorSensor and Tcs34725.
 */
template< class T >
concept ColorReaderConcept = requires( T Reader ) {

    { Reader.turnOn() }             -> std::same_as< bool > ;
    { Reader.readColor() }          -> std::same_as< etl::optional< etl::string_view > > ;
    { T::PERIOD_MS }                -> std::convertible_to< uint32_t > ;
};
