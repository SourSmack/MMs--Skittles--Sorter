#include "FastAccelWrapper.hpp"

etl::optional< FastAccelWrapper >  FastAccelWrapper::create( uint16_t step , uint16_t dir ){
    FastAccelWrapper tmp{step , dir};

    static FastAccelStepperEngine engine {}  ;
    static bool initialized = false;
    if (!initialized) {
        engine.init() ;
        initialized = true;
    }
    tmp.handle = engine.stepperConnectToPin( step , DRIVER_I2S_DIRECT) ;
    if ( !tmp.handle ) return etl::nullopt ; 
    tmp.handle->setDirectionPin( dir );
    tmp.handle->setAutoEnable( true ) ;

    return tmp ;
}
void FastAccelWrapper::enqueue( motionBlock_t  motion){
    stepper_command_s cmd{
        static_cast<uint16_t>(motion.ticks),
        static_cast<uint8_t>(motion.steps),
        motion.dir
    };

    while ( aqeRetry( handle->addQueueEntry( &cmd , run ) ) ) {
        Mission< DefaultMissionPlatformBundle , DefaultMissionBehaviourBundle >::waitMS( 100 ) ;
    }
}  
    
bool FastAccelWrapper::stop(bool instant) {
    run = false ; 
    if ( instant ){
        handle->forceStop();
        return true;
    }

    handle->stopMove();
    return true;
} 
bool FastAccelWrapper::start() {
    run = true ; 
    return true;
}
 