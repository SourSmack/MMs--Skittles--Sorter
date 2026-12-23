#pragma once

#include <cstddef>
#include "etl/array.h"
#include "etl/string_view.h"
#include "moveStructures.hpp"

/**
 * One cup: the colour name the camera or sensor sends for it and the angle of the slide pointing at it.
 */
struct Cup {
    etl::string_view color ;
    double degrees ;
};

/**
 * Layout of the cups. The user fills it in at the start ( app_main ) and gives it to the Sorter,
 * which keeps a copy.
 *
 * Angles are counted from the position of the slide after its homing.
 *
 * Example usage:
 * @code{c}
 * constexpr CupsLayout cupsLayout {
 *     .stepsPerRevolution = 200 ,
 *     .cups = {{ { "red" , 0 } , { "orange" , 60 } , { "yellow" , 120 } , { "purple" , 180 } , { "green" , 240 } }} ,
 *     .unknownDegrees = 300 ,
 * };
 * slideEngine.moveToCup( cupsLayout.positionOf( "red" ) ) ;
 * @endcode
 */
struct CupsLayout {
    static constexpr size_t COLOR_CUPS { 5 } ;

    /* Steps of the slide motor per revolution, e.g. 200 ( 1.8° , full step , no gear ). */
    double stepsPerRevolution ;

    /* Cups with their own colour. */
    etl::array< Cup , COLOR_CUPS > cups ;

    /* Cup for every other colour. */
    double unknownDegrees ;

    /**
     * Finds the cup of a colour.
     *
     * @param color Colour sent by the camera or sensor. It must match exactly, including the letter case.
     *
     * @return Absolute position of the slide at the cup, the unknown cup for any other colour.
     */
    constexpr moveBlock_t positionOf( const etl::string_view color ) const {
        for ( const auto &cup : cups )
            if ( cup.color == color ) return moveBlock_t { stepsOf( cup.degrees ) } ;
        return unknownPosition() ;
    }

    /**
     * Returns the position of the cup for unknown colours.
     *
     * @return Absolute position of the slide at the cup.
     */
    constexpr moveBlock_t unknownPosition() const {
        return moveBlock_t { stepsOf( unknownDegrees ) } ;
    }

private:
    /* Not rounded - the planner rounds the position. */
    constexpr double stepsOf( const double degrees ) const {
        return degrees * stepsPerRevolution / 360.0 ;
    }
};
