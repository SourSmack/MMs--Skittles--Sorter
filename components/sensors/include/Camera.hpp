#pragma once

#include <cstdint>
#include <concepts>
#include "etl/type_traits.h"
#include "etl/utility.h"
#include "Message.hpp"
#include "BitMaskOperations.hpp"

#define CAMERA_WORD_SIZE  32


/**
 * Ready-made text payload: one word from the camera, at most 32 characters. It is trivially
 * copyable, so frames go straight into `text`. There is no '\0' at the end, the number of received
 * characters is CameraMessage::writtenBytes().
 */
struct CameraWord {
    char text[ CAMERA_WORD_SIZE ] ;
};

/**
 * Text message of the camera, ended with '\n' ( not stored ) or after 32 characters.
 */
using CameraMessage = Agua::Message< CameraWord , '\n' > ;


/**
 * Color sensor ( camera ) on UART. Every complete message is stored by Uart and signalled with
 * `inputDetectedBit` in its event group.
 *
 * The object must never be copied or moved: the callback holds `this` and Uart owns a task.
 * Construct it in place ( e.g. etl::optional::emplace ).
 *
 * @param Uart Complete UART type, e.g. Sync::EspUart. Camera takes the message type from it
 *   ( message_t ). Its fromExecutionEvent layout needs the bit `inputDetected`, see
 *   CameraFromExecutionEvent.
 *
 * Example usage:
 * @code{c}
 * struct CameraBehaviour : Sync::DefaultBehaviourBundle { using FromExecution = CameraFromExecutionEvent ; } ;
 * using CameraUart = Sync::EspUart< CameraMessage , 32 , Sync::DefaultPlatformBundle , CameraBehaviour > ;
 *
 * Camera< CameraUart > camera { uartCfg , UART_NUM_1 , rxPin , txPin } ;
 *
 * camera.listenIT() ;
 * if ( camera.eventGroup().waitBits( camera.inputDetectedBit , 1000 ) )
 *     use( camera.getSample().value() ) ;
 * @endcode
 */
template< class Uart >
class Camera
{
public:
    using message_t    = typename Uart::message_t ;
    using eventGroup_t = etl::remove_reference_t< decltype( etl::declval< Uart& >().eventGroup() ) > ;


    /**
     * Set in eventGroup() after every received message.
     */
    static constexpr uint32_t inputDetectedBit { Uart::fromExecutionEvent::inputDetected.bits } ;

    /**
     * Set in eventGroup() when Uart gave up after all its retries and the reinstall, see
     * listenIT(). recover() restarts it.
     */
    static constexpr uint32_t transferFailedBit { Uart::fromExecutionEvent::transferExhaustion.bits } ;

private:
    /* mutable: getSample() is const (SensorConcept), reading the newest message doesn't change the sensor. */
    mutable Uart uart ;

    /**
     * Uart's message-stored callback, runs in the transfer task. Sets `inputDetectedBit`.
     *
     * @param arg The Camera object.
     */
    static void messageStored( void * arg ) ;

public:
    /**
     * Creates the camera and its Uart in place.
     *
     * @param uartArgs Arguments of Uart's constructor.
     */
    template< class... UartArgs >
        requires std::constructible_from< Uart , UartArgs... >
    explicit Camera( UartArgs&&... uartArgs ) ;

    /* The callback holds `this` and Uart owns a task - construct in place, never copy/move. */
    Camera( const Camera & ) = delete ;
    Camera &operator=( const Camera & ) = delete ;

    /**
     * Stops receiving. Messages received so far stay available.
     *
     * @return true if the transfer task finished or wasn't running.
     */
    bool stopListeningIT();

    /**
     * Starts receiving. When Uart already listens the call changes nothing.
     *
     * Uart handles transfer errors by itself: it retries 3 times, then reinstalls the UART for a
     * last try. Only when that fails too it sets `transferFailedBit` in eventGroup() and stops
     * receiving until recover().
     *
     * @return true if Uart is listening.
     */
    bool listenIT();

    /**
     * Restarts receiving after Uart gave up ( `transferFailedBit` ), dropping the bad input.
     *
     * @return true if Uart receives again ( or isn't running - listenIT() starts it ), false if it
     *   couldn't be resumed.
     */
    bool recover();

    /**
     * Same as listenIT(): the camera has no separate power control.
     *
     * @return true if Uart is listening.
     */
    bool turnOn();

    /**
     * Same as stopListeningIT(): the camera has no separate power control.
     *
     * @return true if the transfer task finished or wasn't running.
     */
    bool turnOff();

    /**
     * Returns a copy of the newest message. The message isn't marked as read, so next() can still
     * return it.
     *
     * @return The message, an empty one ( writtenBytes() == 0 ) when nothing was received yet.
     */
    message_t getSample() const;

    /**
     * Returns the oldest unread message in place, without a copy. It is given back when the handle
     * leaves scope.
     *
     * @return Handle of the message, empty if there was none.
     */
    typename message_t::Ptr next() ;

    /**
     * Returns the newest message in place, without a copy, even if it was already read. It is
     * given back when the handle leaves scope.
     *
     * @return Handle of the message, empty if there was none or if it is already held.
     */
    typename message_t::Ptr newest() ;

    /**
     * Returns the event group of Uart. Wait here for `inputDetectedBit`.
     *
     * @return Reference to the event group.
     */
    eventGroup_t &eventGroup() ;
};

#include "../Camera.cpp"
