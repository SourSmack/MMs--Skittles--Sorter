#include "FastAccelWrapper.hpp"
#include "esp_log.h"
#include "driver/gpio.h"

static const char *TAG = "FastAccelWrapper";

/* FastAccelStepper counts the pulses on the step pin ( PCNT ) and enables that interrupt before its
 * timer is set up - a stray edge on a floating pin in that moment crashes it ( NULL in init_stop ).
 * The pin is driven low before connecting, the library takes it over afterwards. */
static void holdStepPinLow( gpio_num_t pin ){
    gpio_reset_pin( pin );
    gpio_set_direction( pin , GPIO_MODE_OUTPUT );
    gpio_set_level( pin , 0 );
}

etl::optional< FastAccelWrapper >  FastAccelWrapper::create( uint16_t step , uint16_t dir , FasDriver generator ){
    FastAccelWrapper tmp{step , dir};

    static FastAccelStepperEngine engine {}  ;
    static bool initialized = false;
    if (!initialized) {
        engine.init() ;
        initialized = true;
    }
    holdStepPinLow( static_cast< gpio_num_t >( step ) );
    tmp.handle = engine.stepperConnectToPin( step , generator ) ;
    if ( !tmp.handle ) return etl::nullopt ; 
    tmp.handle->setDirectionPin( dir );
    tmp.handle->setAutoEnable( true ) ;

    return tmp ;
}
void FastAccelWrapper::enqueue( motionBlock_t  motion){
    /* A pause can't start an empty queue ( AQE_ERROR_EMPTY_QUEUE_TO_START ) - nothing to wait for. */
    if ( motion.steps == 0 && handle->isQueueEmpty() ) return ;

    /* count_up is the direction: dir == true moves backwards. */
    stepper_command_s cmd{
        static_cast<uint16_t>(motion.ticks),
        static_cast<uint8_t>(motion.steps),
        !motion.dir
    };

    while ( true ) {
        const auto result = handle->addQueueEntry( &cmd , run ) ;
        if ( aqeRetryImmediately( result ) ) continue ;
        if ( aqeRetry( result ) ) {
            Mission< DefaultMissionPlatformBundle , DefaultMissionBehaviourBundle >::waitMS( FULL_QUEUE_WAIT_MS ) ;
            continue ;
        }
        if ( !aqeIsOk( result ) ) {
            ESP_LOGE( TAG , "motion rejected ( %d ): ticks %u steps %u" , static_cast<int>( result ) ,
                      static_cast<unsigned>( motion.ticks ) , static_cast<unsigned>( motion.steps ) ) ;
        }
        return ;
    }
}  
    
bool FastAccelWrapper::stop(bool instant) {
    run = false ; 
    if ( instant ){
        /* Drops the queue - the position of the last step made is kept. */
        handle->forceStopAndNewPosition( handle->getCurrentPosition() );
        return true;
    }

    /* The queued motions ( at most the queue length ) are still made, then the motor stops. */
    handle->forceStop();
    return true;
} 
bool FastAccelWrapper::start() {
    /* stop() suspends the queue - every motion would be refused until it is rearmed. */
    if ( handle->areCommandsSuspended() ) handle->resumeCommands() ;
    run = true ; 
    return true;
}
