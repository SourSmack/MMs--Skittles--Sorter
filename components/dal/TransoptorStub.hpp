#pragma once

#include <cstdint>
#include "ObstructionSensorConcept.hpp"

/**
 * Stand-in for Transoptor while no transoptor is connected, see ObstructionSensorConcept. Every
 * call succeeds at once and its event group reports an obstruction at once, so the homing of the
 * slide ends right after it starts: the slide stays where it was at power-up.
 *
 * Example usage:
 * @code{c}
 * using SlideSensorType = TransoptorStub ;
 * TransoptorStub sensor ;
 * sensor.eventGroup().waitBits( TransoptorStub::obstructionDetected , TransoptorStub::eventGroup_t::MAX_DELAY ) ; // true at once
 * @endcode
 */
class TransoptorStub {
public:
    /**
     * Event group that has every bit set: waitBits() returns true at once.
     */
    struct eventGroup_t {
        static constexpr uint32_t MAX_DELAY { UINT32_MAX } ;

        /**
         * Returns at once.
         *
         * @param bits Not used.
         * @param delay Not used.
         *
         * @return Always true.
         */
        bool waitBits( const uint32_t bits , const uint32_t delay ) { (void)bits ; (void)delay ; return true ; }
    };

    static constexpr uint32_t obstructionDetected { 1u << 0 } ;

    bool turnOn()          { return true ; }
    bool turnOff()         { return true ; }
    bool listenIT()        { return true ; }
    bool stopListeningIT() { return true ; }

    /**
     * Returns the state of the beam.
     *
     * @return Always true ( blocked ).
     */
    bool getSample() const { return true ; }

    eventGroup_t &eventGroup() { return group ; }

private:
    eventGroup_t group {} ;
};

static_assert( ObstructionSensorConcept< TransoptorStub > ) ;
