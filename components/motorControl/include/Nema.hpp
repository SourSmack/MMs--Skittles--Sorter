#pragma once

#include <cstdint>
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
 * with a Stepper, which makes them. Its own task passes the motions on.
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
     * Returns the position of the motor. Not implemented yet.
     *
     * @return Always 0.
     */
    long position()   { return 0 ;}


    /**
     * Makes a move, see moveToCup().
     *
     * @param move Move to make.
     * @param flags Options of the move.
     * @param wait Not used yet.
     */
    void move( const moveBlock_t &move  ,const  moveInfo_t flags = {}, const int wait = 0  )  { moveToCup(move, flags, wait); }

    /**
     * Makes a move, see moveToCup().
     *
     * @param move Move to make.
     * @param flags Options of the move.
     * @param wait Not used yet.
     */
    void moveTo( const moveBlock_t &move , const moveInfo_t flags = {}, const int wait = 0   )  { moveToCup(move, flags, wait); }

    /**
     * Makes a move. Does nothing when the engine isn't running.
     *
     * @param move Move to make.
     * @param flags With `enqueue` the move is added to the queue of the planner. Without it the
     *   planner is stopped, the move is calculated at once and the planner is started again.
     * @param wait Not used yet.
     */
    void moveToCup( const moveBlock_t &move , const moveInfo_t flags = {}, const int wait  = 0   ){
        /* seperate task that moves from plannner to stepper and seperate task for planner that makes moves
         * moveToCup  just manages whether instantly make moveo or enqu in normal manner
         * manages que position motionBlock_t */
        if ( !running) return ;

        if  ( flags.enqueue ){

            scurve.enqueue( move ) ;
        }
        else{
            /* TODO (MAYBE) stop engine -> do new steps
             * rn it is sloppy bcs we only skip Planner queue which is unintuitive imo
             * so I'd have to have direct engine steering api 49kkkkk */
            scurve.stop() ;  
            if constexpr (std::same_as<decltype(scurve.calculateFrequency(move)), motionBlock_t>) {
                while ( auto motion  = scurve.calculateFrequency( move ) ){
                    stepper.enqueue( motion ) ; 
                }
            } else {
                scurve.calculateFrequency( move );
            }
            scurve.start();
        }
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
     * Stops the stepper, the planner and the task, waiting until the task finishes.
     *
     * @return Always true.
     */
    bool stop()  {
        stepper.stop(); 
        scurve.stop() ;
        task.join() ;
        running = false ;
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
     * Task function: passes motions from the planner to the stepper. Private, so only this class
     * binds it ( with `this` ) to its own task.
     *
     * @param execution Execution's view of the task.
     * @param arg The Nema object.
     */
    static void dataRelayTask( typename Task::Execution &execution , void * arg ){
        auto& instance = *static_cast< Nema* >( arg ) ;
        auto& scurve = instance.scurve ; 
        auto& stepper = instance.stepper ; 


        
        while ( ! execution.stopRequested() ){
            
            auto queueFull =  execution.waitForMissionEvents( Task::fromMissionEvent::plannersQueueFull , 0 ) ;

            if ( queueFull ){
                if constexpr (requires { scurve.recieve(); }) {
                    motionBlock_t motion{} ;
                    for (auto i{0} ; i < Nema::maxBuffor ; ++i){
                        motion = scurve.recieve() ; 
                        stepper.enqueue( motion ) ;
                    }
                }
                queueFull = false ;
            }
        }
    }


    static constexpr uint32_t ALL { 0u };
    static constexpr uint32_t maxBuffor { 32u } ; 

    int8_t stepPin{ 0 } ;
    int8_t dirPin{ 0 } ;

    Planner  &scurve ; 
    Stepper &stepper ;

    Task task ;  

    bool running { false } ; 

};



