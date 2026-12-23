#pragma once

#include <cstdint>
#include "moveStructures.hpp"

/**
 * The two disks that feed the candies. The user fills it in at the start ( app_main ) and gives it
 * to the Sorter, which keeps a copy.
 *
 * Both disks turn together, the holes of the lower one sit half a pitch further. Within one pitch
 * a candy falls into the chamber ( upper disk ) and out of it ( lower disk ).
 *
 * Example usage:
 * @code{c}
 * constexpr DisksLayout disksLayout { .stepsPerRevolution = 200 , .holes = 10 } ; // pitch: 20 steps
 * @endcode
 */
struct DisksLayout {
    /* Steps of the disks motor per revolution, e.g. 200 ( 1.8° , full step , no gear ). */
    double stepsPerRevolution ;

    /* Holes in one disk. */
    uint32_t holes ;

    /**
     * Returns the distance between two neighbouring holes.
     *
     * @return Distance in steps.
     */
    constexpr double pitch() const { return stepsPerRevolution / holes ; }

    /**
     * Returns the smallest turn of the calibration: 1.8°, one full step of the motor.
     *
     * @return Turn in steps.
     */
    constexpr double calibrationTurn() const { return stepsPerRevolution / 200.0 ; }
};

/**
 * Turns of the disks in steps, measured by Sorter::calibrateDisks().
 */
struct DisksCalibration {
    /* From the start to the first candy in the chamber. It depends on where the disks stood, so
     * it is only informative. */
    double firstFetch { 0 } ;

    /* From a candy in the chamber until it falls out. */
    double flush { 0 } ;

    /* From the empty chamber until the next candy falls in. */
    double fetch { 0 } ;
};
