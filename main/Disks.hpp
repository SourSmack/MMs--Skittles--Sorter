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

    /**
     * Returns the quick turn that looks for the first candy: 7/20 of a pitch. Repeated, it stops at
     * 20 different places of the pitch, so one of them catches a candy from every start angle.
     *
     * @return Turn in steps.
     */
    constexpr double searchTurn() const { return pitch() * 7 / 20 ; }

    /**
     * Returns the quick turn from the place where a candy fell out to the place where the next one
     * lies in the chamber: 12/20 of a pitch. It has to be one move. In small turns the candy falls in
     * while the hole of the lower disk is still partly open, and drops straight through.
     *
     * @return Turn in steps.
     */
    constexpr double fetchTurn() const { return pitch() * 12 / 20 ; }

    /**
     * Returns the extra turn after the place where the test candy fell out, for candies that need a
     * little more: 2/20 of a pitch.
     *
     * @return Turn in steps.
     */
    constexpr double flushMargin() const { return pitch() * 2 / 20 ; }
};

/**
 * Turns of the disks in steps, measured by Sorter::calibrateDisks().
 */
struct DisksCalibration {
    /* From the start to the first candy in the chamber. It depends on where the disks stood, so
     * it is only informative. */
    double firstFetch { 0 } ;

    /* Small turns after which the test candy fell out. It shows where the holes are, the disks
     * are then placed relative to that point. */
    double measuredFlush { 0 } ;

    /* Turn that drops a candy, with DisksLayout::flushMargin(). */
    double flush { 0 } ;

    /* Turn that fetches the next candy. `flush` and `fetch` give exactly one pitch, otherwise the
     * disks would drift away from the holes with every candy. */
    double fetch { 0 } ;
};
