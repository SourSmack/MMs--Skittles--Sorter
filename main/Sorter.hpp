#pragma once

#include <cstdint>
#include "etl/string_view.h"
#include "etl/array.h"




#include "etl/optional.h"
#include "etl/string.h"
#include "etl/limits.h"

#include "Mission.hpp"


#include "ConceptsConfig.hpp"
#include "Cups.hpp"
#include "Disks.hpp"

//#define DRIVER_I2S_DIRECT FasDriver::I2S_DIRECT

#define RX_BUFF_SIZE 1024

#define BIT_SLIDE_ENGINE_FINISHED 1 << 2  
#define BIT_DISK_ENGINE_FINISHED 1 << 3 


#define COLORSENSOR_RX_BUFF_SIZE 64 
#define COLORSENSOR_TX_BUFF_SIZE 64 
#define COLORSENSOR_WORD_SIZE 20 

#define NEMA_FREQ 1000000 
#define u32 uint32_t 

#define makeIsr  true 
#define enqueMove true 

/* The camera or sensor sends it when it sees no candy. */
constexpr etl::string_view emptyChamber{ "unknown" };
/* Infinite steps: the engine spins until it is stopped ( homing ). */
constexpr moveBlock_t spinForever{ etl::numeric_limits< double >::infinity() } ;

#define SORTER_ERR_FLAGS_FUNCTION_GENERATOR(X) \
    X(busy,        0) \
    X(slideEngine, 1) \
    X(disksEngine, 2) \
    X(slideSensor, 3) \
    X(disksSensor, 4) \
    X(homingDisks, 5) \
    X(homingSlide, 6) \
    X(eventGroup,  7) \
    X(calibration, 8)

#define GENERATE_ENUM_MEMBER(name, bit) name = (1 << bit),

/**
 * Error codes, one bit per peripheral or step that failed. Combine them with operator|.
 */
enum class  ErrCode : uint16_t {
    
    OK          = 0 ,
    SORTER_ERR_FLAGS_FUNCTION_GENERATOR( GENERATE_ENUM_MEMBER)
    MAX 
};
#define GENERATE_STRUCT_MEMBER(name, bit) uint16_t name : 1;

/**
 * Status of the Sorter: an ErrCode readable as a whole ( rawMask ) or bit by bit. Converts to true
 * when there is an error.
 */
union sorterErrFlags{
    struct{
        SORTER_ERR_FLAGS_FUNCTION_GENERATOR( GENERATE_STRUCT_MEMBER ) 
    };

    ErrCode rawMask ;

    constexpr sorterErrFlags(): rawMask( ErrCode::OK ){}
    /* implicit conversion */
    constexpr sorterErrFlags( ErrCode err ): rawMask( err ){} 

    constexpr   bool operator!=( const ErrCode err)const {
        return rawMask != err ; 
    }
    constexpr  bool operator==( const ErrCode err)const {
        return rawMask == err ; 
    }
    constexpr explicit  operator bool()const {
        return rawMask != ErrCode::OK ;
    }
};

constexpr ErrCode operator|( const  ErrCode a  , const ErrCode b  ){
    return  static_cast< ErrCode >( 
        static_cast< uint16_t>( a ) | static_cast< uint16_t>( b ) ) ;
}

struct UserHardwareConfiguration ; 

/**
 * Candy sorter. Its task homes both engines and measures the turns of the disks once
 * ( calibrateDisks() ), then sorts candies one by one until it is stopped: the disks fetch a candy,
 * the disks sensor reads its colour, the slide moves to the matching cup and the disks drop the
 * candy.
 *
 * The object must never be copied or moved, because its task holds `this`. Construct it in place
 * ( e.g. etl::optional::emplace ). The peripherals are kept by reference and must outlive it.
 *
 * @param EventFlagsType Event group shared by the sorter, see EventGroupConcept.
 * @param TaskType Task type, see TaskConcept.
 * @param SlideEngineType Engine of the slide, see EngineConcept.
 * @param SlideSensorType Sensor of the slide position with its own event group, see
 *   ObstructionSensorConcept.
 * @param DisksEngineType Engine of the disks, see EngineConcept.
 * @param DisksSensorType Color sensor with its own event group, see SignallingSensorConcept.
 *
 * Example usage:
 * @code{c}
 * etl::optional< genericSorter > sorter ;
 * constexpr CupsLayout cupsLayout { .stepsPerRevolution = 200 , .cups = {{ { "red" , 0 } , ... }} , .unknownDegrees = 300 } ;
 * constexpr DisksLayout disksLayout { .stepsPerRevolution = 200 , .holes = 10 } ;
 * sorter.emplace( eventFlags , slideEngine , slideSensor , disksEngine , disksSensor , cupsLayout , disksLayout ) ;
 *
 * sorter->startSorting() ;
 * if ( sorter->getStatus() ) sorter->stopSorting() ;
 * @endcode
 */
template < 
    EventGroupConcept EventFlagsType ,
    TaskConcept  TaskType  ,

    EngineConcept SlideEngineType , 
    ObstructionSensorConcept SlideSensorType , 

    EngineConcept DisksEngineType, 
    SignallingSensorConcept DisksSensorType 

> 
class Sorter{

    friend class SorterTesting ;

public:


    /* The curve of every move is calculated in this task, as in the task of ScurvePlanner. */
    static constexpr uint32_t DEFAULT_STACK_SIZE { 4096 } ;
    static constexpr uint32_t DEFAULT_PRIORITY   { 4 } ;

    /**
     * Creates the sorter without starting it, see startSorting().
     *
     * @param p_eventGroup Event group shared by the sorter.
     * @param p_slideEngine Engine of the slide.
     * @param p_slidePositionSensor Sensor of the slide position.
     * @param p_disksEngine Engine of the disks.
     * @param p_colorSensor Color sensor of the disks.
     * @param p_cups Layout of the cups, copied.
     * @param p_disks Layout of the disks, copied.
     * @param stackSize Stack size of the task.
     * @param priority Priority of the task.
     */
    Sorter( EventFlagsType  &p_eventGroup , 
            SlideEngineType &p_slideEngine , 
            SlideSensorType &p_slidePositionSensor , 
            DisksEngineType &p_disksEngine , 
            DisksSensorType &p_colorSensor ,
            const CupsLayout &p_cups ,
            const DisksLayout &p_disks ,
            uint32_t stackSize = DEFAULT_STACK_SIZE ,
            uint32_t priority  = DEFAULT_PRIORITY ) : eventGroup( p_eventGroup ) , 
                                                sortingTask( &Sorter::_sortingFunction , this , stackSize , priority ) , 
                                                slideEngine( p_slideEngine ) , 
                                                slidePositionSensor( p_slidePositionSensor) , 
                                                disksEngine( p_disksEngine ) ,
                                                disksSensor( p_colorSensor ) ,
                                                cups( p_cups ) ,
                                                disks( p_disks )
                                                {} 

    /* The owned task holds `this` - the object must never be copied or moved.
     * Construct it in place (e.g. etl::optional::emplace). */
    Sorter( const Sorter & ) = delete ;
    Sorter &operator=( const Sorter & ) = delete ;




    /**
     * Starts the sorting task. Errors are reported by getStatus().
     */
    void startSorting() {
        sortingTask.start() ; 
    } 

    /**
     * Returns the status of the sorter.
     *
     * @return ErrCode::OK, the homing step that failed, ErrCode::calibration when the turns of the
     *   disks couldn't be measured, or ErrCode::disksSensor when the sensor didn't start for
     *   sorting or stopped sending.
     */
    sorterErrFlags getStatus()const{ return status ; }

    /**
     * Returns the measured turns of the disks, see calibrateDisks().
     *
     * @return The turns, etl::nullopt before the calibration.
     */
    const etl::optional< DisksCalibration > &disksCalibration()const{ return calibration ; }

    /**
     * Stops the sorting task and waits until it finishes the current candy.
     *
     * @return Always ErrCode::OK.
     */
    sorterErrFlags stopSorting(){ 
        sortingTask.join() ; 
        return ErrCode::OK ;
    }

    /**
     * Fetches one candy and sorts it, see sortCandyInChamber(). calibrateDisks() must have
     * succeeded before.
     *
     * @return ErrCode::OK, ErrCode::calibration without a calibration, or ErrCode::disksSensor when
     *   the sensor stopped sending. The candy then stays in the chamber.
     */
    sorterErrFlags sortSingleCandy( /*moveBlock_t cupAddress*/ ){
        if ( !calibration ) return ErrCode::calibration ;

        disksEngine.move( moveBlock_t{ calibration->fetch } );
        return sortCandyInChamber() ;
    }

    /**
     * Sorts the candy that is already in the chamber: reads its colour, moves the slide to the cup
     * and drops the candy. A colour without its own cup goes to the cup for unknown ones.
     *
     * @return As sortSingleCandy().
     */
    sorterErrFlags sortCandyInChamber(){
        if ( !calibration ) return ErrCode::calibration ;

        const auto message = readChamber() ;
        if ( !message ) return ErrCode::disksSensor ;

        slideEngine.moveToCup( cups.positionOf( colorOf( *message ) ) ) ;
        disksEngine.move( moveBlock_t{ calibration->flush } );

        return ErrCode::OK ;
    }

    /**
     * Finds with real candies where the holes of the disks are, and sets the turns for sorting.
     * Both engines and the disks sensor must be running.
     *
     * 1. A candy left in the chamber is dropped into its cup.
     * 2. The disks spin until the sensor sees a candy, then they stop ( catchCandy() ).
     * 3. Small turns until it falls out into its cup ( DisksLayout::calibrationTurn() ).
     * 4. One quick turn that must bring the next candy ( DisksLayout::fetchTurn() ).
     *
     * Candies are never fetched in small turns: they would drop straight through both disks.
     *
     * If the candy of point 3 was stuck ( DisksLayout::longestFlush() ) or point 4 brought none, e.g.
     * because its colour is unknown to the sensor, points 2 - 4 are repeated, at most
     * CALIBRATION_ATTEMPTS times in total.
     *
     * Afterwards a candy is in the chamber, see sortCandyInChamber(). Without candies in the
     * funnel the disks turn until one appears or the task is asked to stop.
     *
     * @param execution Execution's view of the sorting task, checked for the request to stop.
     *
     * @return ErrCode::OK, also when it was asked to stop ( disksCalibration() is then empty ),
     *   ErrCode::disksSensor when the sensor stopped sending, ErrCode::disksEngine when the engine
     *   didn't stop or start, or ErrCode::calibration when a candy didn't fall out, the disks kept
     *   stopping too late or no attempt succeeded.
     */
    sorterErrFlags calibrateDisks( typename TaskType::Execution &execution ){
        DisksCalibration measured {} ;

        for ( uint32_t attempt { 0 } ; attempt < CALIBRATION_ATTEMPTS ; ++attempt ){
            /* Left from before the start, or from the previous attempt. */
            const auto message = readChamber() ;
            if ( !message ) return ErrCode::disksSensor ;
            if ( stateOf( *message ) == Chamber::occupied ){
                if ( const auto dropped = dropSlowly( execution ) ; dropped.stopped() ) return dropped.error ;
            }

            if ( const auto caught = catchCandy( execution ) ; caught.stopped() ) return caught.error ;

            const auto dropped = dropSlowly( execution ) ;
            if ( dropped.stopped() ) return dropped.error ;

            disksEngine.move( moveBlock_t{ disks.fetchTurn() } ) ;
            const auto next = readChamber() ;
            if ( !next ) return ErrCode::disksSensor ;

            if ( stateOf( *next ) == Chamber::empty || dropped.steps > disks.longestFlush() ) continue ;

            measured.measuredFlush = dropped.steps ;
            measured.flush = disks.pitch() - disks.fetchTurn() + disks.flushMargin() ;
            measured.fetch = disks.pitch() - measured.flush ;
            calibration = measured ;
            return ErrCode::OK ;
        }
        return ErrCode::calibration ;
    }

    /**
     * Spins the disks until their sensor signals an input, waiting for it up to 3 times. The
     * engine and the sensor are stopped afterwards, the sorting task starts them again.
     *
     * @return ErrCode::OK, or the peripherals that failed.
     */
    sorterErrFlags homingDisks(){

        if ( !disksEngine.start() ) return ErrCode::disksEngine ;
        if ( !disksSensor.listenIT() ) return ErrCode::disksSensor ;  

        disksEngine.move( spinForever   ); 
        

        auto i{4} ;
        while ( --i && !disksSensor.eventGroup().waitBits( DisksSensorType::inputDetectedBit , DisksSensorType::eventGroup_t::MAX_DELAY )){}
        if ( !i ){
            if ( !disksEngine.stop() ) 
                return ErrCode::eventGroup | ErrCode::disksEngine ;
            return  ErrCode::eventGroup  ;
        }  
        

       

        if ( !disksEngine.stop( ) ) return ErrCode::disksEngine;

        if ( !disksSensor.stopListeningIT() ) return ErrCode::disksSensor;

        return ErrCode::OK ;

    }

    /**
     * Moves the slide until its sensor signals an input, waiting for it up to 3 times. The sensor
     * only listens during the homing. The engine is stopped afterwards, its position is then 0.
     *
     * @return ErrCode::OK, or the peripherals that failed.
     */
    sorterErrFlags homingSlide(){

        if ( !slideEngine.start() ) return ErrCode::slideEngine ;
        if ( !slidePositionSensor.listenIT()) return ErrCode::slideSensor ;
        slideEngine.move( spinForever ) ;

        auto i{4} ;
        while ( --i && !slidePositionSensor.eventGroup().waitBits( SlideSensorType::obstructionDetected , SlideSensorType::eventGroup_t::MAX_DELAY )){}
        if ( !i ){
            if ( !slideEngine.stop() ) 
                return ErrCode::eventGroup | ErrCode::slideEngine ;
            return ErrCode::eventGroup ;
        }  
        

        
        if ( !slideEngine.stop( ) ) return  ErrCode::slideEngine ;
        if ( !slidePositionSensor.stopListeningIT() ) return  ErrCode::slideSensor ;



        return ErrCode::OK ; 

    }


private:

    EventFlagsType  &eventGroup ; 

    TaskType sortingTask  ;

    SlideEngineType &slideEngine;
    SlideSensorType &slidePositionSensor;

    DisksEngineType &disksEngine;
    DisksSensorType &disksSensor ;

    /* own copies - the layouts are small DTOs */
    const CupsLayout cups ; 
    const DisksLayout disks ;

    /* measured once by calibrateDisks() */
    etl::optional< DisksCalibration > calibration ;
    


    sorterErrFlags status  ; 

    

    /* move() returns up to about 130 ms before the motor stops and the picture of a camera is
     * late too - messages older than this show the previous state of the chamber. */
    static constexpr uint32_t SETTLE_MS             { 400 } ;
    static constexpr uint32_t MESSAGE_WAIT_MS       { 1000 } ;
    /* So many messages in a row must say the same, at most MAX_MESSAGES are read. */
    static constexpr uint32_t EQUAL_MESSAGES        { 3 } ;
    static constexpr uint32_t MAX_MESSAGES          { 15 } ;

    static constexpr uint32_t CALIBRATION_ATTEMPTS  { 8 } ;
    /* So many candies may drop before the disks stop, more means that the sensor is too slow. */
    static constexpr uint32_t CATCH_ATTEMPTS        { 8 } ;

    enum class Chamber : uint8_t { empty , occupied } ;

    /**
     * Result of catchCandy() and dropSlowly(): the steps made ( not counted in a spin ), the error,
     * and whether the task was asked to stop before the end. The task reports that request only once,
     * so it is kept here.
     */
    struct DisksTurn {
        double steps { 0 } ;
        sorterErrFlags error {} ;
        bool interrupted { false } ;

        /* The chamber is not as wanted. `error` is ErrCode::OK if the task was asked to stop. */
        bool stopped() const { return interrupted || static_cast< bool >( error ) ; }
    };

    /**
     * Returns the text of a message: the colour, or emptyChamber.
     *
     * @param message The message. It must outlive the returned view.
     *
     * @return View of the text.
     */
    static etl::string_view colorOf( const typename DisksSensorType::message_t &message ){
        return { message.value().text , message.writtenBytes() } ;
    }

    static Chamber stateOf( const typename DisksSensorType::message_t &message ){
        return colorOf( message ) == emptyChamber ? Chamber::empty : Chamber::occupied ;
    }

    /**
     * Waits until the disks stand still, then reads what the sensor sees now. Messages from before
     * are dropped.
     *
     * @return The message repeated EQUAL_MESSAGES times in a row, or the last one if they kept
     *   changing. etl::nullopt when the sensor didn't send anything for MESSAGE_WAIT_MS.
     */
    etl::optional< typename DisksSensorType::message_t > readChamber(){
        TaskType::waitMS( SETTLE_MS ) ;
        /* Clears the signal of an old message. */
        disksSensor.eventGroup().waitBits( DisksSensorType::inputDetectedBit , 0 ) ;

        etl::optional< typename DisksSensorType::message_t > newest ;
        uint32_t equal { 0 } ;
        for ( uint32_t i { 0 } ; i < MAX_MESSAGES && equal < EQUAL_MESSAGES ; ++i ){
            if ( !disksSensor.eventGroup().waitBits( DisksSensorType::inputDetectedBit , MESSAGE_WAIT_MS ) ) return etl::nullopt ;

            const auto message = disksSensor.getSample() ;
            equal = ( newest && colorOf( *newest ) == colorOf( message ) ) ? equal + 1 : 1 ;
            newest = message ;
        }
        return newest ;
    }

    /**
     * Spins the disks until the sensor sees a candy in the chamber, then stops them. It works from
     * every start angle. There is no limit on waiting for a candy ( the funnel may be empty ).
     *
     * If the candy dropped before the disks stopped, they spin again, at most CATCH_ATTEMPTS times in
     * total.
     *
     * @param execution Execution's view of the sorting task, checked for the request to stop.
     *
     * @return The error: ErrCode::disksSensor when the sensor stopped sending, ErrCode::disksEngine
     *   when the engine didn't stop or start, ErrCode::calibration when every candy dropped. The disks
     *   stand still in every case but ErrCode::disksEngine.
     */
    DisksTurn catchCandy( typename TaskType::Execution &execution ){
        const moveBlock_t search { spinForever.steps , spinForever.startSpeed , spinForever.startAcc , disks.searchSpeed() } ;
        DisksTurn caught {} ;

        for ( uint32_t attempt { 0 } ; attempt < CATCH_ATTEMPTS ; ++attempt ){
            disksEngine.move( search ) ;

            bool seen { false } ;
            while ( !seen && !caught.stopped() ){
                if ( execution.stopRequested() ) caught.interrupted = true ;
                else if ( !disksSensor.eventGroup().waitBits( DisksSensorType::inputDetectedBit , MESSAGE_WAIT_MS ) ) caught.error = ErrCode::disksSensor ;
                else seen = stateOf( disksSensor.getSample() ) == Chamber::occupied ;
            }

            /* Only stop() ends a spin, the next moves need the engine running again. */
            if ( !disksEngine.stop() || !disksEngine.start() ) caught.error = ErrCode::disksEngine ;
            if ( caught.stopped() ) return caught ;

            const auto message = readChamber() ;
            if ( !message ){
                caught.error = ErrCode::disksSensor ;
                return caught ;
            }
            if ( stateOf( *message ) == Chamber::occupied ) return caught ;
        }
        caught.error = ErrCode::calibration ;
        return caught ;
    }

    /**
     * Drops the candy from the chamber into its cup in small turns ( DisksLayout::calibrationTurn() ),
     * to see when it falls out.
     *
     * @param execution Execution's view of the sorting task, checked for the request to stop.
     *
     * @return The steps made, or the error: ErrCode::disksSensor when the sensor stopped sending,
     *   ErrCode::calibration when the candy didn't fall out within two pitches.
     */
    DisksTurn dropSlowly( typename TaskType::Execution &execution ){
        DisksTurn turned {} ;

        /* The cup must be there before the candy falls. */
        const auto candy = readChamber() ;
        if ( !candy ){
            turned.error = ErrCode::disksSensor ;
            return turned ;
        }
        slideEngine.moveToCup( cups.positionOf( colorOf( *candy ) ) ) ;

        while ( turned.steps < 2 * disks.pitch() ){
            if ( execution.stopRequested() ){
                turned.interrupted = true ;
                return turned ;
            }
            disksEngine.move( moveBlock_t{ disks.calibrationTurn() } ) ;
            turned.steps += disks.calibrationTurn() ;

            const auto message = readChamber() ;
            if ( !message ){
                turned.error = ErrCode::disksSensor ;
                return turned ;
            }
            if ( stateOf( *message ) == Chamber::empty ) return turned ;
        }
        turned.error = ErrCode::calibration ;
        return turned ;
    }

    /**
     * Task function: homing and the calibration of the disks once, then sorting in a loop with the
     * disks sensor listening. Private, so only this class binds it ( with `this` ) to its own task.
     *
     * @param execution Execution's view of the task.
     * @param pvParameter The Sorter object.
     */
    static void _sortingFunction( typename TaskType::Execution &execution , void *pvParameter){
        auto& instance = *static_cast< Sorter * >( pvParameter ) ;
        auto& status = instance.status ;

        static bool isHoomed{ false } ;

        if ( !isHoomed){
            if ( instance.homingSlide() != ErrCode::OK){
                status = ErrCode::homingSlide ; 
                return ;
                } 
            if ( instance.homingDisks() != ErrCode::OK ){
                status = ErrCode::homingDisks; 
                return ; 
                }
            isHoomed = true; 
        }

        if ( status != ErrCode::OK ) return ;

        /* The homing stopped both engines. */
        if ( !instance.slideEngine.start() ){
            status = ErrCode::slideEngine ;
            return ;
        }
        if ( !instance.disksEngine.start() ){
            status = ErrCode::disksEngine ;
            return ;
        }

        /* Start-up sequence after the homing: measures the turns of the disks. The last candy of the
         * measurement stays in the chamber and is sorted first. */
        if ( !instance.calibration ){
            /* Starts the sensor after homingDisks() stopped it, does nothing when it runs. */
            if ( !instance.disksSensor.listenIT() ){
                status = ErrCode::disksSensor ;
                return ;
            }
            status = instance.calibrateDisks( execution ) ;
            if ( status != ErrCode::OK || !instance.calibration ) return ;

            status = instance.sortCandyInChamber() ;
            if ( status != ErrCode::OK ) return ;
        }

        while ( ! execution.stopRequested() ){
            /* The sensor retries and reinstalls by itself - this bit means it gave up. */
            if ( instance.disksSensor.eventGroup().waitBits( DisksSensorType::transferFailedBit , 0 ) ){
                status = ErrCode::disksSensor ;
                return ;
            }
            /* Starts the sensor after homingDisks() stopped it, does nothing when it runs. */
            if ( !instance.disksSensor.listenIT() ){
                status = ErrCode::disksSensor ;
                return ;
            }
            status = instance.sortSingleCandy() ;
            if ( status != ErrCode::OK ) return ;
        }


    }

};







