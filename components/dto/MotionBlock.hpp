#pragma once

#include <cstdint>

/**
 * One motion for a stepper: `steps` steps, `ticks` apart ( 0 steps is a pause of `ticks` ).
 * `dir` true moves backwards ( negative steps ). Converts to false when all fields are 0, which
 * marks the end of a move.
 */
struct motionBlock_t
{
    uint32_t ticks ;
    uint32_t steps ;
    bool dir : 1 ;

    operator bool() const {
        if ( ticks == 0 && steps == 0 && dir == 0 ) return false ;
        return true ;
    }
    bool operator==(const motionBlock_t&) const = default;
};
