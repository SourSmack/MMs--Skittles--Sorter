#pragma once

#include <concepts>
#include <cstdint>
#include "etl/span.h"

/**
 * Registers of an I2C device, see I2cRegisters.
 */
template< class T >
concept RegistersConcept = requires( T Registers , const uint8_t address , const uint8_t value , etl::span< uint8_t > data , const uint32_t ms ) {
    { Registers.open() }                  -> std::same_as< bool > ;
    { Registers.write( address , value ) } -> std::same_as< bool > ;
    { Registers.read( address , data ) }  -> std::same_as< bool > ;
    { T::waitMS( ms ) }                   -> std::same_as< void > ;
};
