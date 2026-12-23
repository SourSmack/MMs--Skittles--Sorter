
#pragma once
#include "moveStructures.hpp"
#include <concepts>
#include "etl/optional.h"
#include "etl/array.h"
#include "etl/string_view.h"



/**
 * Event group the Sorter can wait on, see EventGroup.
 */
template < class T >
concept EventGroupConcept = requires(   T EventGroup , const T  ConstEventGroup , 

                                        const uint32_t flagsBits , 
                                        //typename T::GroupType &p_eventGroup ,
                                        const uint32_t idx ,
                                        const uint32_t message , const uint32_t delay ){
    //requires  std::constructible_from< T , EventGroupType , etl::array<  EventGroupMembersType EventGroupType::* , 32 >> ;
    //{ T::create( p_eventGroup,  flagsBits )} -> std::same_as< etl::optional< T >> ;
    
    { EventGroup.waitBits( message , delay ) } -> std::same_as< bool > ;
    { T::MAX_DELAY } -> std::convertible_to< uint32_t > ;
    

};     


/**
 * Motor engine: starts, stops and makes moves, see Nema.
 */
template< class T >
concept EngineConcept = requires( T Engine, const T ConstEngine , 
                            //const int8_t stepPin , const int8_t dirPin , typename T::Planner &planner ,typename T::Stepper &engine  , typename T::Task  &task, 
                            const moveBlock_t &move  ,const  moveInfo_t flags =  {}, const int wait  = 0 ) {

    //requires !std::default_initializable< T >;

    //{ T::create(  stepPin ,  dirPin ,  planner , engine  , task )} -> std::same_as< etl::optional< T >> ;
    { ConstEngine.isRunning() } -> std::same_as< bool > ; 
    { Engine.position() }       -> std::same_as< long > ;
    
    { Engine.start() } -> std::same_as< bool > ;
    { Engine.stop()  } -> std::same_as< bool > ;

    { Engine.move(      move , flags , wait ) } -> std::same_as< void > ; 
    { Engine.moveTo(    move , flags , wait ) } -> std::same_as< void > ;
    { Engine.moveToCup( move , flags , wait ) } -> std::same_as< void > ;


};

/**
 * Planner turning moves into motions, see ScurvePlanner. It either returns motions
 * ( calculateFrequency() and recieve() ) or passes them on by itself ( calculateFrequency()
 * returning void ).
 */
template<class T>
concept PlannerConcept = requires( T Planner , T ConstPlanner , 
                                    const moveBlock_t &move ){

    { Planner.stop() }          -> std::same_as< bool > ;
    { Planner.start() }         -> std::same_as< bool > ;
    { Planner.enqueue( move ) } ;
    requires (requires {
        { Planner.calculateFrequency( move ) } -> std::same_as< motionBlock_t > ;
        { Planner.recieve() }                  -> std::same_as< motionBlock_t > ;
    } || requires {
        { Planner.calculateFrequency( move ) } -> std::same_as< void > ;
    });
    
};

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

/**
 * Sensor that can be turned on, read and listened to, see Transoptor. The type of a
 * sample is up to the sensor.
 */
template< class T > 
concept SensorConcept =     
                    requires( T Sensor , const T ConstSensor ) {

    { Sensor.turnOn()}              -> std::same_as< bool > ;
    { Sensor.turnOff()}             -> std::same_as< bool > ;
    ConstSensor.getSample() ;
    { Sensor.stopListeningIT()}     -> std::same_as< bool >   ;
    { Sensor.listenIT()}            -> std::same_as< bool >   ;
};

/**
 * Sensor signalling an obstruction in its own event group, with `obstructionDetected` in
 * eventGroup(), see Transoptor.
 */
template< class T >
concept ObstructionSensorConcept =
                    SensorConcept< T > &&
                    EventGroupConcept< typename T::eventGroup_t > &&
                    requires( T Sensor ) {

    { Sensor.eventGroup() }         -> std::same_as< typename T::eventGroup_t& > ;
    { T::obstructionDetected }      -> std::convertible_to< uint32_t > ;
};

/**
 * Sensor signalling its input in its own event group, with `inputDetectedBit` in eventGroup(), see
 * Camera. Its sample is a text message ( T::message_t ): value().text holds writtenBytes()
 * characters. `transferFailedBit` in eventGroup() means the sensor gave up receiving after its
 * own retries.
 */
template< class T >
concept SignallingSensorConcept =
                    SensorConcept< T > &&
                    EventGroupConcept< typename T::eventGroup_t > &&
                    requires( T Sensor , const T ConstSensor , const typename T::message_t message ) {

    { Sensor.eventGroup() }         -> std::same_as< typename T::eventGroup_t& > ;
    { T::inputDetectedBit }         -> std::convertible_to< uint32_t > ;
    { ConstSensor.getSample() }     -> std::same_as< typename T::message_t > ;
    { +message.value().text }       -> std::same_as< const char* > ;
    { message.writtenBytes() }      -> std::convertible_to< size_t > ;
    { T::transferFailedBit }        -> std::convertible_to< uint32_t > ;
};

/**
 * Simple colour sensor read by the ESP32: PolledColorSensor calls readColor() every PERIOD_MS and
 * makes a SignallingSensorConcept of it. The names are the ones of CupsLayout, "unknown" is an empty
 * chamber and etl::nullopt a failed reading. See OwnColorSensor and Tcs34725.
 */
template< class T >
concept ColorReaderConcept = requires( T Reader ) {

    { Reader.turnOn() }             -> std::same_as< bool > ;
    { Reader.readColor() }          -> std::same_as< etl::optional< etl::string_view > > ;
    { T::PERIOD_MS }                -> std::convertible_to< uint32_t > ;
};

/*
template < PlannerConcept Planner , StepperConcept Stepper , TaskConcept Task > 
class Nema;

class ScurvePlanner;
class FastAccelWrapper;
class Task;


using EngineType  = Nema;
using PlannerType = ScurvePlanner;
using StepperType = FastAccelWrapper;
using TaskType    = Task;
*/
