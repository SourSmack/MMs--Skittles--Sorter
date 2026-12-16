#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "driver/gpio.h"


/**
 * Transoptor ( light barrier ) signalling a blocked beam from an interrupt, see SensorConcept. The
 * pin of the phototransistor is an input with a pull-down: high in light, low when the beam is
 * blocked.
 *
 * The object must never be copied or moved, because the interrupt holds its address. Construct it
 * in place ( e.g. etl::optional::emplace ).
 *
 * Example usage:
 * @code{c}
 * FreeRTOSEventGroup events ;
 * EventGroupIsrTransoptor sensor { PHOTO_PIN , EMITTER_PIN , events.handle() , INPUT_BIT } ;
 *
 * if ( sensor.turnOn() && sensor.listenIT() )
 *     events.waitBits( INPUT_BIT , events.MAX_DELAY ) ;
 * @endcode
 */
class EventGroupIsrTransoptor  
{
private:
    uint32_t phototransistorPin;
    uint32_t emitterPin;

    EventGroupHandle_t eventGroup ;
    EventBits_t inputBits ;

    /* called by the interrupt: defaultCallback , the one from the constructor or userCallback */
    void (*isrCallback)( void* ) ;
    void *isrCallbackArgument ;

    /* added with addUserCallback() , nullptr - none */
    void (*userCallback)( void* ) { nullptr } ;

    /* set by the first successful configure() */
    bool configured { false } ;


    /**
     * Configures the pins and registers isrCallback. Does nothing after the first success.
     *
     * @return true if the sensor is configured. After a failure it can be called again.
     */
    bool configure() ;

    /**
     * Registers isrCallback as the interrupt handler of the phototransistor's pin, instead of the
     * previous one.
     *
     * @return true if it was registered.
     */
    bool registerIsrCallback() ;

    /**
     * Default interrupt callback: turns the interrupt of the pin off and sets the bits in the
     * event group. Runs in an interrupt, so it only uses the FromISR API.
     *
     * @param arg The EventGroupIsrTransoptor object.
     */
    static void defaultCallback( void* arg ) ;

public: 

    /**
     * Creates the sensor. The pins aren't touched until turnOn() or listenIT().
     *
     * @param photoPin Pin of the phototransistor.
     * @param emitPin Pin of the emitter.
     * @param p_eventGroup Event group signalled by defaultCallback.
     * @param p_inputBits Bits set by defaultCallback on input.
     * @param p_isrCallback Interrupt callback, called with the address of this object. See
     *   addUserCallback() for what it may do.
     */
    EventGroupIsrTransoptor( uint32_t photoPin ,
                             uint32_t emitPin ,
                             EventGroupHandle_t p_eventGroup ,
                             EventBits_t p_inputBits ,
                             void (*p_isrCallback)( void* ) = defaultCallback ) ;

    EventGroupIsrTransoptor( const EventGroupIsrTransoptor & ) = delete ;
    EventGroupIsrTransoptor &operator=( const EventGroupIsrTransoptor & ) = delete ;

    /**
     * Adds the user's interrupt callback and makes it the active one, instead of defaultCallback.
     *
     * The bits in the event group are then no longer set, unless the callback sets them itself.
     * The callback runs in an interrupt: it must be short, use only the FromISR API and should be
     * IRAM_ATTR. The interrupt stays on, so the callback is called on every input.
     *
     * @param callback Function to call, nullptr brings defaultCallback back.
     * @param argument Argument passed to the callback.
     *
     * @return true if the callback is active, false if it couldn't be registered.
     */
    bool addUserCallback( void (*callback)( void* ) , void *argument = nullptr ) ;

    /**
     * Turns the interrupt on: a falling edge of the phototransistor ( blocked beam ) calls the
     * callback. With defaultCallback the interrupt turns itself off after the first input; call
     * listenIT() again to wait for the next one.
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
