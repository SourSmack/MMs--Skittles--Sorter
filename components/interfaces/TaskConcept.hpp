#pragma once

#include <concepts>
#include <cstdint>

/**
 * Task with two-way signalling, see Mission. The owner uses the task itself, the task function
 * only gets T::Execution.
 */
template< class T>
concept TaskConcept = 
                    requires( 
                                T Task , const T ConstTask ,
                                typename T::Execution &Execution ,         /* execution's view of the task */
                                const typename T::fromMissionEvent toExecution ,  /* typed bits: Mission -> execution */
                                const typename T::fromExecutionEvent toMission ,  /* typed bits: execution -> Mission */
                                void * arg ,  const uint32_t stackSize , const uint32_t priority,  //  etl::optional< T> T::createTask( ... ) 
                                const uint32_t ms , 
                                const uint32_t message , const uint32_t delay   
                                                ){

    /* Owners construct their task in place, binding their private static entry point with `this`. */
    requires std::constructible_from< T , void (*)( typename T::Execution& , void* ) , void* , uint32_t , uint32_t > ;

    //{ T::create(  task ,  arg ,   stackSize ,  priority) }  -> std::same_as< etl::optional< T >> ;
    //requires !std::destructible<T> ; // private/protected : ~T(){ .... } ;

    //{ Task.set( task , arg , stackSize , priority  ) } -> std::same_as< bool > ;
    { Task.notifyExecution( toExecution ) }      -> std::same_as< bool > ;
    { Task.requestExecutionStop() }   -> std::same_as< bool > ;
    { Task.join() }          -> std::same_as< bool > ; 
    { Task.start() } -> std::same_as< bool > ;
    { Task.waitForExecutionEvents( toMission , delay ) } -> std::same_as< bool > ;

    /* execution side - only through the Execution passed to the task function */
    { Execution.stopRequested() }                          -> std::same_as< bool > ;
    { Execution.waitForMissionEvents( toExecution , delay ) } -> std::same_as< bool > ;
    { Execution.notifyMission( toMission ) }               -> std::same_as< bool > ;

    { T::waitMS( ms )} -> std::same_as<void> ;
    { T::MAX_DELAY } -> std::convertible_to< uint32_t > ;


 
};
