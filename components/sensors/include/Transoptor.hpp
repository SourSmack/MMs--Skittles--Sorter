#pragma once

#include <cstdint>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "driver/gpio.h"
#include "soc/gpio_num.h"


/**
 * Transoptor ( light barrier ) signalling a blocked beam from an interrupt, see
 * ObstructionSensorConcept. The pin of the phototransistor is an input with a pull-down: high in
 * light, low when the beam is blocked. A falling edge sets `obstructionDetected` in the
 * transoptor's own event group.
 *
 * The object must never be copied or moved, because the interrupt holds its address and the event
 * group owns its kernel object. Construct it in place ( e.g. etl::optional::emplace ).
 *
 * @param EventGroup Event group owned by the transoptor, with handle() for the FromISR API, see
 *   InlineOS EventGroup.
 * @param ObstructionBit Bit set in the event group when the beam gets blocked.
 *
 * Example usage:
 * @code{c}
 * Transoptor< FreeRTOSEventGroup , 1u << 0 > sensor { PHOTO_PIN , EMITTER_PIN } ;
 *
 * if ( sensor.turnOn() && sensor.listenIT() )
 *     sensor.eventGroup().waitBits( sensor.obstructionDetected , sensor.eventGroup().MAX_DELAY ) ;
 * @endcode
 */
template< class EventGroup , uint32_t ObstructionBit >
class Transoptor
{
public:
    using eventGroup_t = EventGroup ;

    /**
     * Set in eventGroup() by the interrupt when the beam gets blocked.
     */
    static constexpr uint32_t obstructionDetected { ObstructionBit } ;

private:
    uint32_t phototransistorPin;
    uint32_t emitterPin;

    eventGroup_t group ;

    /* user's callback, called by isrCallbackTrampoline() instead of defaultIsrCallback() ; nullptr - none */
    void (*isrCallback)( void* ) ;
    void *isrCallbackArgument ;

    /* set by the first successful configure() */
    bool configured { false } ;


    /**
     * Configures the pins and registers isrCallbackTrampoline() as the interrupt handler. Does
     * nothing after the first success.
     *
     * @return true if the sensor is configured. After a failure it can be called again.
     */
    bool configure() ;

    /**
     * Interrupt handler registered with gpio_isr_handler_add(), always with this object. Calls
     * isrCallback( isrCallbackArgument ) if there is one, otherwise defaultIsrCallback().
     *
     * @param arg The Transoptor object.
     */
    static void isrCallbackTrampoline( void* arg ) ;

    /**
     * Turns the interrupt of the pin off and sets `obstructionDetected` in the event group. Runs in
     * an interrupt, so it only uses the FromISR API.
     */
    void defaultIsrCallback() ;

public:

    /**
     * Creates the sensor. The pins aren't touched until turnOn() or listenIT().
     *
     * @param photoPin Pin of the phototransistor.
     * @param emitPin Pin of the emitter.
     * @param p_isrCallback User's interrupt callback, called with the address of this object
     *   instead of defaultIsrCallback(), nullptr - none. See addUserCallback() for what it may do.
     */
    Transoptor( uint32_t photoPin ,
                uint32_t emitPin ,
                void (*p_isrCallback)( void* ) = nullptr ) ;

    Transoptor( const Transoptor & ) = delete ;
    Transoptor &operator=( const Transoptor & ) = delete ;

    /**
     * Sets the user's interrupt callback, called instead of defaultIsrCallback(). The interrupt
     * handler itself is not registered again. Call it while the sensor isn't listening.
     *
     * `obstructionDetected` is then no longer set, unless the callback sets it itself. The
     * interrupt stays on, so the callback is called on every input. The callback runs in an
     * interrupt: it must be short, use only the FromISR API and should be IRAM_ATTR.
     *
     * @param callback Function to call, nullptr brings defaultIsrCallback() back.
     * @param argument Argument passed to the callback.
     *
     * @return Always true.
     */
    bool addUserCallback( void (*callback)( void* ) , void *argument = nullptr ) ;

    /**
     * Returns the event group. Wait here for `obstructionDetected`.
     *
     * @return Reference to the event group owned by the transoptor.
     */
    eventGroup_t &eventGroup() ;

    /**
     * Turns the interrupt on: a falling edge of the phototransistor ( blocked beam ) calls the
     * callback. With defaultIsrCallback() the interrupt turns itself off after the first input;
     * call listenIT() again to wait for the next one.
     *
     * @return true if the interrupt is on.
     */
    bool listenIT()  ;

    /**
     * Reads the phototransistor.
     *
     * @return 1 if its level is high. 0 if it is low or a pin is not set.
     */
    uint32_t getSample()const   ;

    /**
     * Turns the interrupt off.
     *
     * @return true if the interrupt type was set.
     */
    bool stopListeningIT()   ;


    /**
     * Turns the emitter on.
     *
     * @return true if the level was set, false if it failed or a pin is not set.
     */
    bool turnOn();

    /**
     * Turns the emitter off.
     *
     * @return true if the level was set, false if it failed or a pin is not set.
     */
    bool turnOff()  ;

};

#include "../Transoptor.cpp"
