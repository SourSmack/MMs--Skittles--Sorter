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
     * Returns the speed of the spin that looks for the first candy: one pitch per second. A candy
     * then lies in the chamber for about 0.5 s, in that time the sensor has to see it and the disks
     * have to stop. Slower, the candies drop straight through both disks; faster, there is less time.
     *
     * @return Speed in steps / s.
     */
    constexpr double searchSpeed() const { return pitch() ; }

    /**
     * Returns the quick turn from the place where a candy fell out to the place where the next one
     * lies in the chamber: 14/20 of a pitch. It has to be one move. In small turns the candy falls in
     * while the hole of the lower disk is still partly open, and drops straight through.
     *
     * @return Turn in steps.
     */
    constexpr double fetchTurn() const { return pitch() * 14 / 20 ; }

    /**
     * Returns the extra turn after the place where the test candy fell out: 4/20 of a pitch. Some
     * candies fall out earlier or later than the test candy, the margin leaves room on both sides.
     *
     * @return Turn in steps.
     */
    constexpr double flushMargin() const { return pitch() * 4 / 20 ; }

    /**
     * Returns the longest turn that drops a candy lying in the chamber: 11/20 of a pitch. One that
     * needed more was stuck, so it doesn't show where the hole is.
     *
     * @return Turn in steps.
     */
    constexpr double longestFlush() const { return pitch() * 11 / 20 ; }
};

/**
 * Turns of the disks in steps, measured by Sorter::calibrateDisks().
 */
struct DisksCalibration {
    /* Small turns after which the test candy fell out, informative: it depends on where the disks
     * stopped. The place where it fell out shows the hole, the disks are placed relative to it. */
    double measuredFlush { 0 } ;

    /* Turn that drops a candy, with DisksLayout::flushMargin(). */
    double flush { 0 } ;

    /* Turn that fetches the next candy. `flush` and `fetch` give exactly one pitch, otherwise the
     * disks would drift away from the holes with every candy. */
    double fetch { 0 } ;
};
