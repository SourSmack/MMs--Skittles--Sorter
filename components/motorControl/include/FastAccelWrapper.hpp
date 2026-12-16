#pragma  once
#include <FastAccelStepperEngine.h>
#include "../../../main/ConceptsConfig.hpp" 
#include <FastAccelStepper.h>
#include "Mission.hpp"
#include <cstdlib>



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
     *
     * @return The stepper, or etl::nullopt if the engine couldn't connect it.
     */
    static  etl::optional< FastAccelWrapper >  create( uint16_t step , uint16_t dir );

    /**
     * Adds a motion to the hardware queue. Blocks while the queue is full, trying again every 100
     * ms.
     *
     * @param motion Motion to make. `ticks` is cut to 16 bits and `steps` to 8 bits.
     */
    void enqueue( motionBlock_t  motion) ; 
    
    /**
     * Stops the motor.
     *
     * @param instant true stops at once, false slows down first.
     *
     * @return Always true.
     */
    bool stop(bool instant = false  ) ; 

    /**
     * Lets the motions passed to enqueue() start the motor.
     *
     * @return Always true.
     */
    bool start(); 
    

};


static_assert( StepperConcept< FastAccelWrapper> , "FastAccelWrapper doesn't meet StepperConcept requirments!\n");



