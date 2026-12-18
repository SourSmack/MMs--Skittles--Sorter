#pragma once

#include <cstdint>
#include <algorithm>
#include <string_view>




#include "etl/optional.h"
#include "etl/string.h"

#include "Mission.hpp"


#include "ConceptsConfig.hpp"

//#define DRIVER_I2S_DIRECT FasDriver::I2S_DIRECT

#define RX_BUFF_SIZE 1024

#define BIT_SLIDE_ENGINE_FINISHED 1 << 2  
#define BIT_DISK_ENGINE_FINISHED 1 << 3 


#define COLORSENSOR_RX_BUFF_SIZE 64 
#define COLORSENSOR_TX_BUFF_SIZE 64 
#define COLORSENSOR_WORD_SIZE 20 

#define NEMA_FREQ 1000000 
#define u32 uint32_t 

#define RED_CUP_DEGREE_POS 30 
#define ORANGE_CUP_DEGREE_POS 30 
#define YELLOW_CUP_DEGREE_POS 30 
#define PURPLE_CUP_DEGREE_POS 30 
#define GREEN_CUP_DEGREE_POS 30 
#define UNKNOWN_CUP_DEGREE_POS 30 

#define makeIsr  true 
#define enqueMove true 

/* encapsulte this logic into one object */
constexpr  etl::array<moveBlock_t , 6> cupsMoves{ 
    moveBlock_t { RED_CUP_DEGREE_POS  } , 
    moveBlock_t { ORANGE_CUP_DEGREE_POS  } ,
    moveBlock_t {  YELLOW_CUP_DEGREE_POS } ,
    moveBlock_t { PURPLE_CUP_DEGREE_POS } ,
    moveBlock_t { GREEN_CUP_DEGREE_POS  } , 
    moveBlock_t { UNKNOWN_CUP_DEGREE_POS } 

};

inline constexpr auto UNKNOWN_CUP_IDX = cupsMoves.size() - 1 ;

/* Names of the colours sent by the camera, in the order of cupsMoves ( without the unknown one ). */
inline constexpr etl::array< std::string_view , UNKNOWN_CUP_IDX > cupsColors{ "red" , "orange" , "yellow" , "purple" , "green" } ;

/**
 * Finds the cup for a colour.
 *
 * @param color Name of the colour. It must match exactly, including the letter case.
 *
 * @return Index in cupsMoves, UNKNOWN_CUP_IDX for a colour without its own cup.
 */
constexpr std::size_t cupIdxOf( const std::string_view color ){
    for ( std::size_t i{0} ; i < cupsColors.size() ; ++i )
        if ( cupsColors[ i ] == color ) return i ;
    return UNKNOWN_CUP_IDX ;
}

constexpr moveBlock_t flushCandy{ 2 }; 
constexpr moveBlock_t fetchCandy{ 1 }; 
constexpr moveBlock_t spinForever{ 0 } ;

#define SORTER_ERR_FLAGS_FUNCTION_GENERATOR(X) \
    X(busy,        0) \
    X(slideEngine, 1) \
    X(disksEngine, 2) \
    X(slideSensor, 3) \
    X(disksSensor, 4) \
    X(homingDisks, 5) \
    X(homingSlide, 6) \
    X(eventGroup,  7)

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
 * Candy sorter. Its task homes both engines once, then sorts candies one by one until it is
 * stopped: the disks fetch a candy, the disks sensor reads its colour, the slide moves to the
 * matching cup and the disks drop the candy.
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
 * sorter.emplace( eventFlags , slideEngine , slideSensor , disksEngine , disksSensor ) ;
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


    static constexpr uint32_t DEFAULT_STACK_SIZE { 2048 } ;
    static constexpr uint32_t DEFAULT_PRIORITY   { 4 } ;

    /**
     * Creates the sorter without starting it, see startSorting().
     *
     * @param p_eventGroup Event group shared by the sorter.
     * @param p_slideEngine Engine of the slide.
     * @param p_slidePositionSensor Sensor of the slide position.
     * @param p_disksEngine Engine of the disks.
     * @param p_colorSensor Color sensor of the disks.
     * @param stackSize Stack size of the task.
     * @param priority Priority of the task.
     */
    Sorter( EventFlagsType  &p_eventGroup , 
            SlideEngineType &p_slideEngine , 
            SlideSensorType &p_slidePositionSensor , 
            DisksEngineType &p_disksEngine , 
            DisksSensorType &p_colorSensor ,
            uint32_t stackSize = DEFAULT_STACK_SIZE ,
            uint32_t priority  = DEFAULT_PRIORITY ) : eventGroup( p_eventGroup ) , 
                                                sortingTask( &Sorter::_sortingFunction , this , stackSize , priority ) , 
                                                slideEngine( p_slideEngine ) , 
                                                slidePositionSensor( p_slidePositionSensor) , 
                                                disksEngine( p_disksEngine ) ,
                                                disksSensor( p_colorSensor )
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
     * @return ErrCode::OK, the homing step that failed, or ErrCode::disksSensor when the sensor
     *   didn't start for sorting.
     */
    sorterErrFlags getStatus()const{ return status ; }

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
     * Sorts one candy. A colour without its own cup goes to the cup for unknown ones.
     *
     * @return Always ErrCode::OK.
     */
    sorterErrFlags sortSingleCandy( /*moveBlock_t cupAddress*/ ){
        
        disksEngine.move( fetchCandy  );
        const auto message = disksSensor.getSample() ;
        const std::string_view color{ message.value().text , message.writtenBytes() } ;

        slideEngine.moveToCup( cupsMoves[ cupIdxOf( color ) ] ) ; 
        disksEngine.move( flushCandy  );

        return ErrCode::OK ;
    }

    /**
     * Spins the disks until their sensor signals an input, waiting for it up to 3 times. The
     * sensor is stopped afterwards, the sorting task starts it again.
     *
     * @return ErrCode::OK, or the peripherals that failed.
     */
    sorterErrFlags homingDisks(){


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
     * only listens during the homing.
     *
     * @return ErrCode::OK, or the peripherals that failed.
     */
    sorterErrFlags homingSlide(){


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
    


    sorterErrFlags status  ; 
    

    /**
     * Task function: homing once, then sorting in a loop with the disks sensor listening. Private, so only this class binds it
     * ( with `this` ) to its own task.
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

        while ( ! execution.stopRequested() ){
            /* Before every candy: homingDisks() stops the sensor, and a transfer error pauses it. It
             * keeps listening after the loop, so its input doesn't pile up unread. */
            if ( !instance.disksSensor.listenIT() ){
                status = ErrCode::disksSensor ;
                return ;
            }
            instance.sortSingleCandy() ;
        }


    }

};







