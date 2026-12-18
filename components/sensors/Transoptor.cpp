/* Implementation of Transoptor - included by Transoptor.hpp. */

#define TRANSOPTOR_TEMPLATE template< class EventGroup , uint32_t ObstructionBit >
#define TRANSOPTOR Transoptor< EventGroup , ObstructionBit >

/*-----------------------------------------------------------*/

TRANSOPTOR_TEMPLATE
TRANSOPTOR::Transoptor( uint32_t photoPin ,
                        uint32_t emitPin ,
                        void (*p_isrCallback)( void* ) )
    : phototransistorPin( photoPin ) , emitterPin( emitPin ) ,
      isrCallback( p_isrCallback ) , isrCallbackArgument( this ) {}

TRANSOPTOR_TEMPLATE
bool TRANSOPTOR::configure()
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

    /* Registered once - callbacks are swapped by addUserCallback() */
    configured = gpio_isr_handler_add( (gpio_num_t)phototransistorPin , isrCallbackTrampoline , this ) == ESP_OK ;
    return configured ;
}

TRANSOPTOR_TEMPLATE
bool TRANSOPTOR::addUserCallback( void (*callback)( void* ) , void *argument )
{
    isrCallback = callback ;
    isrCallbackArgument = argument ;
    return true ;
}

TRANSOPTOR_TEMPLATE
typename TRANSOPTOR::eventGroup_t &TRANSOPTOR::eventGroup()
{
    return group ;
}

TRANSOPTOR_TEMPLATE
bool TRANSOPTOR::listenIT(void)
{
    if ( !configure() ) return false ;
    if ( gpio_set_intr_type( (gpio_num_t)phototransistorPin, GPIO_INTR_NEGEDGE) != ESP_OK) return false ;
    /* defaultIsrCallback turns the interrupt off after every input */
    if ( gpio_intr_enable( (gpio_num_t)phototransistorPin ) != ESP_OK ) return false ;
    return true;
}

TRANSOPTOR_TEMPLATE
bool TRANSOPTOR::stopListeningIT(void)
{
    if ( gpio_set_intr_type( (gpio_num_t)phototransistorPin, GPIO_INTR_DISABLE) != ESP_OK) return false ;
    return true ;
}

/*-----------------------------------------------------------*/

/* Interrupt */

TRANSOPTOR_TEMPLATE
void TRANSOPTOR::isrCallbackTrampoline( void * arg )
{
    auto *instance = static_cast< Transoptor* >( arg ) ;

    if ( instance->isrCallback != nullptr )
        instance->isrCallback( instance->isrCallbackArgument ) ;
    else
        instance->defaultIsrCallback() ;
}

TRANSOPTOR_TEMPLATE
void TRANSOPTOR::defaultIsrCallback()
{
    gpio_intr_disable( (gpio_num_t)phototransistorPin ) ;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE ;

    BaseType_t result = xEventGroupSetBitsFromISR(
                group.handle() ,
                obstructionDetected ,
                &xHigherPriorityTaskWoken ) ;

    if (result == pdPASS && xHigherPriorityTaskWoken == pdTRUE)
        portYIELD_FROM_ISR( xHigherPriorityTaskWoken);
}

/*-----------------------------------------------------------*/

/* Emitter and reading */

TRANSOPTOR_TEMPLATE
bool TRANSOPTOR::turnOn(void)
{
    if ( !phototransistorPin || !emitterPin) return false;
    if ( !configure() ) return false ;

    if ( gpio_set_level( (gpio_num_t)emitterPin, 1 ) != ESP_OK ) return false  ;

    return true ;
}

TRANSOPTOR_TEMPLATE
bool TRANSOPTOR::turnOff(void)
{
    if ( !phototransistorPin || !emitterPin) return false;
    if ( !configure() ) return false ;

    if ( gpio_set_level( (gpio_num_t)emitterPin, 0 ) != ESP_OK ) return false  ;

    return true ;
}

TRANSOPTOR_TEMPLATE
uint32_t TRANSOPTOR::getSample()const
{
    if ( !phototransistorPin || !emitterPin) return 0u;

    if ( !gpio_get_level( (gpio_num_t)phototransistorPin ))  return 0u ;

    return 1u ;
}

#undef TRANSOPTOR
#undef TRANSOPTOR_TEMPLATE
