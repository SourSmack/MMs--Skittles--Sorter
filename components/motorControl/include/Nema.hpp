#pragma once

#include <cstdint>
#include <cmath>
#include "../../../main/ConceptsConfig.hpp" 




#include "etl/optional.h"
#include "cstdint"
#include "BitMaskOperations.hpp"
//#include "Mission.hpp"

struct message_t{
    uint8_t dataRelayStart : 1 { 0 } ;
    uint8_t dataRelayLoopON : 1 { 0 }   ; 
    uint8_t plannerStart : 1 {0 } ;
    uint8_t plannerLoopON : 1 { 0 } ;
    uint8_t plannersQueueFull : 1  { 0 }  ; 
    
};
inline message_t message{};

typedef enum {
    ERR = - 1 , 
    OK 
}err_code_t;

/**
 * Mission -> execution layout of Nema's task: Nema's own bit `plannersQueueFull` and the bits
 * Mission needs.
 */
struct NemaFromMissionEvent : BitMaskOperations< NemaFromMissionEvent > {
    using BitMaskOperations::BitMaskOperations ;
    static const NemaFromMissionEvent plannersQueueFull , freeEventBits , stopMission , pauseMission , resumeMission ;
};
inline constexpr NemaFromMissionEvent NemaFromMissionEvent::plannersQueueFull { 1u << 0 } ;
inline constexpr NemaFromMissionEvent NemaFromMissionEvent::freeEventBits     { 0x1FFFFFFEu } ;
inline constexpr NemaFromMissionEvent NemaFromMissionEvent::stopMission       { 1u << 29 } ;
inline constexpr NemaFromMissionEvent NemaFromMissionEvent::pauseMission      { 1u << 30 } ;
inline constexpr NemaFromMissionEvent NemaFromMissionEvent::resumeMission     { 1u << 31 } ;


/**
 * Stepper motor engine, see EngineConcept. Connects a Planner, which turns moves into motions,
 * with a Stepper, which makes them. A finite move is passed on in the calling task, which returns
 * when the last motion is in the stepper's queue. A move of infinite steps ( spin until stop() )
 * goes through the planner's queue and the engine's own task passes its motions on.
 *
 * The engine counts its position in steps: move() is relative, moveTo() and moveToCup() go to an
 * absolute position. The position where an infinite move is stopped becomes 0 ( homing ).
 *
 * The object must never be copied or moved, because its task holds `this`. Construct it in place
 * ( e.g. etl::optional::emplace ).
 *
 * @param Planner Planner type, see PlannerConcept.
 * @param Stepper Stepper type, see StepperConcept.
 * @param Task Task type, see TaskConcept. Its Mission -> execution layout needs the bit
 *   `plannersQueueFull`.
 *
 * Example usage:
 * @code{c}
 * etl::optional< EngineType > engine ;
 * engine.emplace( STEP_PIN , DIR_PIN , planner , stepper ) ;
 *
 * engine->start() ;
 * engine->move( moveBlock_t { 200 } ) ;
 * @endcode
 */
template < PlannerConcept Planner , StepperConcept Stepper , TaskConcept Task > 
    requires requires { { Task::fromMissionEvent::plannersQueueFull } -> std::same_as< const typename Task::fromMissionEvent& > ; }
class Nema  
{
public:
    friend class NemaTesting ;

    static constexpr uint32_t DEFAULT_STACK_SIZE { 2048 } ;
    static constexpr uint32_t DEFAULT_PRIORITY   { 4 } ;

    /**
     * Creates the engine without starting it, see start().
     *
     * @param stepPin Step pin.
     * @param dirPin Direction pin.
     * @param p_scurve Planner. It must outlive the engine.
     * @param p_stepper Stepper. It must outlive the engine.
     * @param stackSize Stack size of the task.
     * @param priority Priority of the task.
     */
    Nema( int8_t stepPin , int8_t dirPin , Planner &p_scurve , Stepper &p_stepper ,
          uint32_t stackSize = DEFAULT_STACK_SIZE , uint32_t priority = DEFAULT_PRIORITY ):
        stepPin(stepPin) , dirPin( dirPin ), scurve( p_scurve ) , stepper( p_stepper) ,
        task( &Nema::dataRelayTask , this , stackSize , priority ){}

    /* The owned task holds `this` - the object must never be copied or moved.
     * Construct it in place (e.g. etl::optional::emplace). */
    Nema( const Nema & ) = delete ;
    Nema &operator=( const Nema & ) = delete ;


    /**
     * Checks whether the engine was started.
     *
     * @return true between start() and stop().
     */
    bool isRunning()const  { return running ;}

    /**
     * Returns the position of the motor: the steps passed to the stepper since the last homing.
     *
     * @return Position in steps.
     */
    long position()   { return currentPosition ;}


    /**
     * Makes a move relative to the current position. Does nothing when the engine isn't running.
     *
     * @param move Move to make, `steps` is the distance. Infinite steps spin until stop().
     * @param flags With `enqueue` the move is added to the queue of the planner. Without it the
     *   planner is stopped, the move is calculated at once and the planner is started again.
     * @param wait Not used yet.
     */
    void move( const moveBlock_t &move  ,const  moveInfo_t flags = {}, const int wait = 0  )  {
        if ( !running ) return ;

        /* Spinning has no end, it can't be made in the calling task. */
        if ( std::isinf( move.steps ) ){
            homing = true ;
            scurve.enqueue( move ) ;
            return ;
        }

        if  ( flags.enqueue ){
            scurve.enqueue( move ) ;
            currentPosition += std::lround( move.steps ) ;
            return ;
        }

        /* The move skips the planner's queue: stop its task, calculate here, start it again. */
        scurve.stop() ;  
        if constexpr (std::same_as<decltype(scurve.calculateFrequency(move)), motionBlock_t>) {
            while ( auto motion  = scurve.calculateFrequency( move ) ){
                stepper.enqueue( motion ) ; 
                currentPosition += motion.dir ? -static_cast< long >( motion.steps ) : static_cast< long >( motion.steps ) ;
            }
        } else {
            scurve.calculateFrequency( move );
            currentPosition += std::lround( move.steps ) ;
        }
        scurve.start();
    }

    /**
     * Goes to an absolute position, see move().
     *
     * @param move Move to make, `steps` is the target position. Infinite steps spin until stop().
     * @param flags Options of the move.
     * @param wait Not used yet.
     */
    void moveTo( const moveBlock_t &move , const moveInfo_t flags = {}, const int wait = 0   )  {
        if ( std::isinf( move.steps ) ) return this->move( move , flags , wait ) ;

        moveBlock_t relative { move } ;
        relative.steps = move.steps - static_cast< double >( currentPosition ) ;
        this->move( relative , flags , wait ) ;
    }

    /**
     * Goes to the absolute position of a cup, see moveTo().
     *
     * @param move Move to make, `steps` is the position of the cup.
     * @param flags Options of the move.
     * @param wait Not used yet.
     */
    void moveToCup( const moveBlock_t &move , const moveInfo_t flags = {}, const int wait  = 0   ){
        moveTo( move , flags , wait ) ;
    }


    /**
     * Not implemented yet.
     */
    void update(const uint32_t blocksToUpdate = ALL)  {}

/**
 * Not implemented yet.
 */
void flush(const uint32_t motionsToFlush = ALL)  {}

    /**
     * Stops the task, the stepper and the planner, waiting until the task finishes. After an
     * infinite move the position where it stopped becomes 0.
     *
     * @return Always true.
     */
    bool stop()  {
        /* The task first, so it can't pass another motion to the stopped stepper. */
        task.join() ;
        stepper.stop(); 
        scurve.stop() ;
        running = false ;

        if ( homing ){
            currentPosition = 0 ;
            homing = false ;
        }
        return true ;
    }

    /**
     * Starts the stepper, the planner and the task.
     *
     * @return Always true.
     */
    bool start()  {
        stepper.start();
        scurve.start() ; 
        task.start() ;

        running  = true ;

        return true; 
     }

private:

    /**
     * Task function: passes the motions of the planner's queue to the stepper, waiting
     * RELAY_WAIT_MS when there is none. Private, so only this class binds it ( with `this` ) to
     * its own task.
     *
     * @param execution Execution's view of the task.
     * @param arg The Nema object.
     */
    static void dataRelayTask( typename Task::Execution &execution , void * arg ){
        auto& instance = *static_cast< Nema* >( arg ) ;
        auto& scurve = instance.scurve ; 
        auto& stepper = instance.stepper ; 

        while ( ! execution.stopRequested() ){
            if constexpr (requires { scurve.recieve(); }) {
                if ( auto motion = scurve.recieve() ){
                    stepper.enqueue( motion ) ;
                    continue ;
                }
            }
            execution.waitMS( RELAY_WAIT_MS ) ;
        }
    }


    static constexpr uint32_t ALL { 0u };
    static constexpr uint32_t RELAY_WAIT_MS { 10u } ; 

    int8_t stepPin{ 0 } ;
    int8_t dirPin{ 0 } ;

    Planner  &scurve ; 
    Stepper &stepper ;

    Task task ;  

    bool running { false } ; 

    long currentPosition { 0 } ;
    bool homing { false } ;

};



