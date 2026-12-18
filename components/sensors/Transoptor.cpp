#include "EventGroupIsrTransoptor.hpp"
#include "esp_attr.h"


EventGroupIsrTransoptor::EventGroupIsrTransoptor( uint32_t photoPin ,
                                                  uint32_t emitPin ,
                                                  EventGroupHandle_t p_eventGroup ,
                                                  EventBits_t p_inputBits ,
                                                  void (*p_isrCallback)( void* ) )
    : phototransistorPin( photoPin ) , emitterPin( emitPin ) ,
      eventGroup( p_eventGroup ) , inputBits( p_inputBits ) ,
      isrCallback( p_isrCallback ) , isrCallbackArgument( this ) {}

bool EventGroupIsrTransoptor::configure()
{
    if ( configured ) return true ;

    gpio_config_t photoGpio {} ;
    photoGpio.pin_bit_mask = 1ULL << phototransistorPin ;
    photoGpio.mode = GPIO_MODE_INPUT ; 
    photoGpio.pull_up_en = GPIO_PULLUP_DISABLE ;
    photoGpio.pull_down_en = GPIO_PULLDOWN_ENABLE ;
    photoGpio.intr_type = GPIO_INTR_DISABLE ;   /* falling edge - set by listenIT() */

    gpio_config_t emitGpio {} ;
    emitGpio.pin_bit_mask = 1ULL << emitterPin ;
    emitGpio.mode = GPIO_MODE_OUTPUT ; 
    emitGpio.pull_up_en = GPIO_PULLUP_DISABLE ; 
    emitGpio.pull_down_en = GPIO_PULLDOWN_ENABLE ; 
    emitGpio.intr_type   = GPIO_INTR_DISABLE ; 

    if ( gpio_config( &photoGpio ) != ESP_OK ) return false ;
    if ( gpio_config( &emitGpio ) != ESP_OK ) return false ;

    /* One service for all pins - another sensor may have installed it already. */
    const esp_err_t installed = gpio_install_isr_service( 0 ) ;
    if ( installed != ESP_OK && installed != ESP_ERR_INVALID_STATE ) return false ;

    configured = registerIsrCallback() ;
    return configured ;
}

bool EventGroupIsrTransoptor::registerIsrCallback()
{
    return gpio_isr_handler_add( (gpio_num_t)phototransistorPin , isrCallback , isrCallbackArgument ) == ESP_OK ;
}

bool EventGroupIsrTransoptor::addUserCallback( void (*callback)( void* ) , void *argument )
{
    userCallback = callback ;

    isrCallback = ( userCallback != nullptr ) ? userCallback : defaultCallback ;
    isrCallbackArgument = ( userCallback != nullptr ) ? argument : this ;

    /* Before configuration it is only stored - configure() registers it. */
    return !configured || registerIsrCallback() ;
}

bool  EventGroupIsrTransoptor::listenIT(void)  
{
    if ( !configure() ) return false ;
    if ( gpio_set_intr_type( (gpio_num_t)phototransistorPin, GPIO_INTR_NEGEDGE) != ESP_OK) return false ;
    /* defaultCallback turns the interrupt off after every input */
    if ( gpio_intr_enable( (gpio_num_t)phototransistorPin ) != ESP_OK ) return false ;
    return true; 
}

bool  EventGroupIsrTransoptor::stopListeningIT(void)   
{
    if ( gpio_set_intr_type( (gpio_num_t)phototransistorPin, GPIO_INTR_DISABLE) != ESP_OK) return false ;
    return true ;
}


void IRAM_ATTR EventGroupIsrTransoptor::defaultCallback(  void * arg){
    

    EventGroupIsrTransoptor* instance = static_cast< EventGroupIsrTransoptor* >( arg ) ;

    gpio_intr_disable((gpio_num_t) instance->phototransistorPin);

    BaseType_t xHigherPriorityTaskWoken = pdFALSE ; 

    BaseType_t result = xEventGroupSetBitsFromISR(
                instance->eventGroup, 
                instance->inputBits, 
                &xHigherPriorityTaskWoken ) ;
                
    if (result == pdPASS && xHigherPriorityTaskWoken == pdTRUE) 
        portYIELD_FROM_ISR( xHigherPriorityTaskWoken);

}


bool EventGroupIsrTransoptor::turnOn(void)
{
    if ( !phototransistorPin || !emitterPin) return false; 
    if ( !configure() ) return false ;

    if ( gpio_set_level( (gpio_num_t)emitterPin, 1 ) != ESP_OK ) return false  ; 

    return true ;
}
bool EventGroupIsrTransoptor::turnOff(void)
{
    if ( !phototransistorPin || !emitterPin) return false; 
    if ( !configure() ) return false ;

    if ( gpio_set_level( (gpio_num_t)emitterPin, 0 ) != ESP_OK ) return false  ; 

    return true ;
}


uint32_t EventGroupIsrTransoptor::getSample()const 
{
    if ( !phototransistorPin || !emitterPin) return 0u; 

    if ( !gpio_get_level( (gpio_num_t)phototransistorPin ))  return 0u ;

    return 1u ;
}
 
