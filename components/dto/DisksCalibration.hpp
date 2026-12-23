#pragma once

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
