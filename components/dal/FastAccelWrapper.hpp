#pragma once

#include <cstdint>
#include <FastAccelStepper.h>
#include <FastAccelStepperEngine.h>
#include "etl/optional.h"
#include "MotionBlock.hpp"
#include "StepperConcept.hpp"



/**
 * Stepper motor driven by the FastAccelStepper library, see StepperConcept. Created with create().
 *
 * Example usage:
 * @code{c}
 * auto stepper = FastAccelWrapper::create( STEP_PIN , DIR_PIN ) ;
 * if ( stepper ) {
 *     stepper->start() ;
 *     stepper->enqueue( motion ) ;
 * }
 * @endcode
 */
class FastAccelWrapper   {
private:
    uint16_t step{ 0 };
    uint16_t dir{ 0 };
    bool run{ false } ;

    /* The queue holds about 128 ms of motions ( 32 x 4 ms ), waiting longer would empty it. One
     * FreeRTOS tick at 100 Hz. */
    static constexpr uint32_t FULL_QUEUE_WAIT_MS { 10 } ;

    FastAccelStepper *handle { nullptr };

    FastAccelWrapper() = default ;
    FastAccelWrapper( uint16_t pstep , uint16_t pdir ):step(pstep) , dir(pdir) {} 


public:

    /**
     * Connects a stepper to its pins. The first call also initialises the FastAccelStepper engine,
     * shared by all steppers.
     *
     * @param step Step pin.
     * @param dir Direction pin.
     * @param generator FastAccelStepper's pulse generator ( DRIVER_MCPWM_PCNT , DRIVER_RMT ... ). Not
     *   every chip has all of them. By default the library chooses one.
     *
     * @return The stepper, or etl::nullopt if the engine couldn't connect it.
     */
    static  etl::optional< FastAccelWrapper >  create( uint16_t step , uint16_t dir ,
                                                        FasDriver generator = DRIVER_DONT_CARE );

    /**
     * Adds a motion to the hardware queue. Blocks while the queue is full, trying again every
     * FULL_QUEUE_WAIT_MS. A motion the queue refuses is logged and dropped. A pause on an empty
     * queue is skipped.
     *
     * @param motion Motion to make. `ticks` is cut to 16 bits and `steps` to 8 bits, `dir` true
     *   moves backwards.
     */
    void enqueue( motionBlock_t  motion) ; 
    
    /**
     * Stops the motor and suspends the queue until start().
     *
     * @param instant true drops the queued motions, false lets them finish first ( up to about
     *   128 ms ).
     *
     * @return Always true.
     */
    bool stop(bool instant = false  ) ; 

    /**
     * Lets the motions passed to enqueue() start the motor, rearming the queue after stop().
     *
     * @return Always true.
     */
    bool start(); 
    

};


static_assert( StepperConcept< FastAccelWrapper> , "FastAccelWrapper doesn't meet StepperConcept requirments!\n");
