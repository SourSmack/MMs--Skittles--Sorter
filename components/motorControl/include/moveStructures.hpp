#pragma once
#include "cstdint"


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


/**
 * One move with an S-curve profile: speed up, travel, slow down.
 *
 * Units: steps for distances, steps / time unit for speeds, steps / time unit^2 for accelerations.
 */
struct moveBlock_t
{

    double steps { 0 } ;
    /* measureUnit / speedUnit^2 |   measureUnit^2 / speedUnit
     * describes accelaration and constant movement */
    double startAcc { 0 }  , maxAcc { 0  } ,  endAcc { 0} ; 

    double startSpeed { 0  } , traversalSpeed { 0 } , endSpeed { 0 } ; 

    /* how many units to make with assigned speed in regards to part of the move (start,traversal,end) */
    double startSteps{0} , traversalSteps{0} , endSteps  {0}; 

    /**
     * Creates a move and divides its steps between the three parts. If the move is too short for
     * the given speeds and accelerations, only the three parts are set to 0: the speeds and
     * accelerations are kept, the planner fits a short move by itself. The defaults suit a 1.8°
     * motor in full step ( 200 steps / revolution ).
     *
     * @param steps Length of the move, negative for the other direction. Infinity spins until the
     *   engine is stopped.
     * @param ss Start speed.
     * @param sa Start acceleration. Must not be 0.
     * @param ts Traversal speed.
     * @param es End speed.
     * @param ea End acceleration. Must not be 0.
     */
    constexpr moveBlock_t( double  steps , double ss =  0 , double sa = 400 , double ts = 200 , double es  = 0 , double ea = 400): steps( steps ) , startAcc(sa) , maxAcc( sa > ea ? sa : ea ) , endAcc(ea), startSpeed(ss) , traversalSpeed(ts) ,  endSpeed(es) {

        startSteps = (( ts * ts ) - ( ss * ss ))  / ( 2.0f*sa )  ; 
        endSteps =  (( es * es)  - ( ts * ts ))  / ( 2.0f * ea ); 
        traversalSteps = steps - ( startSteps + endSteps ) ;

        if ( startSteps > steps || endSteps > steps || ( traversalSteps < 0 ) || ( startSteps + endSteps  + traversalSteps) > steps ){
            startSteps =  traversalSteps =  endSteps = 0 ;
        }

    }
    constexpr moveBlock_t() = default ;
    bool operator==(const moveBlock_t&) const = default;
};



/**
 * Options of a move:
 * - IrqWhenFinished: signal the end of the move. Not used yet.
 * - enqueue: add the move to the queue of the planner instead of making it at once.
 */
struct moveInfo_t 
{
    bool IrqWhenFinished : 1  ; 
    bool enqueue : 1 ;

    moveInfo_t():IrqWhenFinished(false), enqueue(false){}
    moveInfo_t(bool irq , bool enq):IrqWhenFinished(irq), enqueue(enq){}
};