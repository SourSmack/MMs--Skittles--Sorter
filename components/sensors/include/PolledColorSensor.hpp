#pragma once

#include <cstdint>
#include <concepts>
#include "etl/algorithm.h"
#include "etl/byte.h"
#include "etl/optional.h"
#include "etl/string_view.h"
#include "etl/utility.h"
#include "Message.hpp"
#include "../../../main/ConceptsConfig.hpp"

/**
 * Text payload of a colour sensor: the name of one colour, without '\0' at the end. The number of
 * characters is ColorMessage::writtenBytes().
 */
struct ColorWord {
    char text[ 16 ] ;
};

using ColorMessage = Agua::Message< ColorWord > ;

/**
 * Turns a simple reader ( ColorReaderConcept ) into a colour sensor for the Sorter
 * ( SignallingSensorConcept ). Its task reads a colour every Reader::PERIOD_MS, stores it and sets
 * `inputDetectedBit`. After MAX_FAILURES failed reads in a row it sets `transferFailedBit` and stops.
 *
 * The object must never be copied or moved, because its task holds `this`. Construct it in place
 * ( e.g. etl::optional::emplace ).
 *
 * @param Reader Reads one colour, see ColorReaderConcept.
 * @param Task Task type, see TaskConcept.
 * @param EventGroup_t Event group with setBits() and waitBits(), e.g. FreeRTOSEventGroup.
 * @param Mutex_t Mutex with lock() and unlock(), e.g. FreeRTOSMutex.
 *
 * Example usage:
 * @code{c}
 * PolledColorSensor< OwnColorSensor , TaskType , FreeRTOSEventGroup , FreeRTOSMutex > sensor ;
 *
 * sensor.listenIT() ;
 * if ( sensor.eventGroup().waitBits( sensor.inputDetectedBit , 1000 ) )
 *     use( sensor.getSample().value() ) ;
 * @endcode
 */
template< ColorReaderConcept Reader , TaskConcept Task , EventGroupConcept EventGroup_t , class Mutex_t >
class PolledColorSensor
{
    friend class PolledColorSensorTesting ;

public:
    using message_t    = ColorMessage ;
    using eventGroup_t = EventGroup_t ;

    /* Set in eventGroup() after every colour read. */
    static constexpr uint32_t inputDetectedBit   { 1u << 0 } ;
    /* Set in eventGroup() when the sensor gave up, listenIT() starts it again. */
    static constexpr uint32_t transferFailedBit  { 1u << 1 } ;

    static constexpr uint32_t MAX_FAILURES       { 3 } ;
    static constexpr uint32_t DEFAULT_STACK_SIZE { 4096 } ;
    static constexpr uint32_t DEFAULT_PRIORITY   { 4 } ;

    /**
     * Creates the sensor and its reader in place, without starting them.
     *
     * @param readerArgs Arguments of Reader's constructor.
     */
    template< class... ReaderArgs >
        requires std::constructible_from< Reader , ReaderArgs... >
    explicit PolledColorSensor( ReaderArgs&&... readerArgs )
        : reader( etl::forward< ReaderArgs >( readerArgs )... ) ,
          task( &PolledColorSensor::pollingTask , this , DEFAULT_STACK_SIZE , DEFAULT_PRIORITY ) {}

    PolledColorSensor( const PolledColorSensor & ) = delete ;
    PolledColorSensor &operator=( const PolledColorSensor & ) = delete ;

    /**
     * Turns the reader on and starts reading. Does nothing when it already reads.
     *
     * @return true if the sensor is reading.
     */
    bool listenIT(){
        if ( task.isRunning() ) return true ;
        /* A task that gave up has finished, but it still has to be joined. */
        if ( !task.join() || !reader.turnOn() ) return false ;
        return task.start() ;
    }

    /**
     * Stops reading. The last colour stays available.
     *
     * @return true if the task finished or wasn't running.
     */
    bool stopListeningIT() { return task.join() ; }

    /**
     * Same as listenIT().
     */
    bool turnOn()  { return listenIT() ; }

    /**
     * Same as stopListeningIT().
     */
    bool turnOff() { return stopListeningIT() ; }

    /**
     * Returns a copy of the newest colour.
     *
     * @return The message, an empty one ( writtenBytes() == 0 ) when nothing was read yet.
     */
    message_t getSample() const {
        lock.lock() ;
        const message_t copy { newest } ;
        lock.unlock() ;
        return copy ;
    }

    /**
     * Returns the event group. Wait here for `inputDetectedBit`.
     *
     * @return Reference to the event group.
     */
    eventGroup_t &eventGroup() { return events ; }

private:
    Reader reader ;
    eventGroup_t events {} ;
    mutable Mutex_t lock {} ;       /* guards `newest` */
    message_t newest {} ;
    Task task ;                     /* last: destroyed first, so the task never outlives the rest */

    /**
     * Stores a colour as the newest message. A name longer than ColorWord is cut.
     *
     * @param color Name of the colour.
     */
    void store( const etl::string_view color ){
        message_t message {} ;
        const auto space = message.writableSpace() ;
        const size_t size = etl::min( color.size() , static_cast< size_t >( space.size() ) ) ;
        for ( size_t i { 0 } ; i < size ; ++i ) space[ i ] = static_cast< etl::byte >( color[ i ] ) ;
        message.addWrittenBytes( static_cast< uint16_t >( size ) ) ;

        lock.lock() ;
        newest = message ;
        lock.unlock() ;
    }

    /**
     * Task function: reads until it is stopped or the reader keeps failing.
     *
     * @param execution Execution's view of the task.
     * @param arg The PolledColorSensor object.
     */
    static void pollingTask( typename Task::Execution &execution , void *arg ){
        auto &instance = *static_cast< PolledColorSensor* >( arg ) ;
        uint32_t failures { 0 } ;

        while ( !execution.stopRequested() ){
            /* First, so that a sensor just turned on has a result. */
            Task::waitMS( Reader::PERIOD_MS ) ;

            if ( const auto color = instance.reader.readColor() ){
                failures = 0 ;
                instance.store( *color ) ;
                instance.events.setBits( inputDetectedBit ) ;
            }
            else if ( ++failures >= MAX_FAILURES ){
                instance.events.setBits( transferFailedBit ) ;
                return ;
            }
        }
    }
};
