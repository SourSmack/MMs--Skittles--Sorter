#pragma once

#include <concepts>
#include <cstdint>
#include "MotionBlock.hpp"

/**
 * Stepper motor making motions, see FastAccelWrapper.
 */
template< class T > 
concept StepperConcept  = requires( T Stepper , const T ConstStepper , 
                                    const motionBlock_t  motion ,
                                    const uint16_t step , const uint16_t dir ) { 

    //requires ! std::default_initializable<T> ; 
    { Stepper.enqueue(   motion) } -> std::same_as<void > ;
    
    { Stepper. stop() }   -> std::same_as< bool > ;
    { Stepper.start() } -> std::same_as< bool > ;
    //{ T::create( step , dir ) }  -> std::same_as< etl::optional< T >> ;
};
