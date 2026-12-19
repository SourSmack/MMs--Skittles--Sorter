/* Implementation of Camera - included by Camera.hpp. */

/*-----------------------------------------------------------*/

/**
 * Execution -> Mission layout of the camera's UART: Camera's own bit `inputDetected` and the bits
 * Courier and Mission need.
 */
struct CameraFromExecutionEvent : BitMaskOperations< CameraFromExecutionEvent > {
    using BitMaskOperations::BitMaskOperations ;
    static const CameraFromExecutionEvent inputDetected , freeEventBits , transferExhaustion , executionPaused , missionFinished , reservedEventBits ;
};
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::inputDetected      { 1u << 0 } ;
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::freeEventBits      { 0x007FFFE6u } ;
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::transferExhaustion { 1u << 3 } ;
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::executionPaused    { 1u << 4 } ;
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::missionFinished    { 1u << 23 } ;
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::reservedEventBits  { 0xFF000000u } ; /* top 8 bits of a FreeRTOS event group */
static_assert( ( uint64_t{ CameraFromExecutionEvent::inputDetected.bits } + CameraFromExecutionEvent::freeEventBits.bits + CameraFromExecutionEvent::transferExhaustion.bits + CameraFromExecutionEvent::executionPaused.bits + CameraFromExecutionEvent::missionFinished.bits + CameraFromExecutionEvent::reservedEventBits.bits ) == 0xFFFFFFFFu ,
               "CameraFromExecutionEvent bits must cover all 32 bits and not overlap" ) ;

/*-----------------------------------------------------------*/

/* Camera */

template< class Uart >
template< class... UartArgs >
    requires std::constructible_from< Uart , UartArgs... >
Camera< Uart >::Camera( UartArgs&&... uartArgs )
    : uart( etl::forward< UartArgs >( uartArgs )... )
{
    uart.setMessageStoredCallback( messageStored , this ) ;
}

template< class Uart >
void Camera< Uart >::messageStored( void * arg )
{
    auto &instance = *static_cast< Camera* >( arg ) ;
    instance.eventGroup().setBits( inputDetectedBit ) ;
}

template< class Uart >
typename Camera< Uart >::message_t Camera< Uart >::getSample() const
{
    message_t message {} ;   /* stays empty when nothing was received yet */
    uart.template receive< Uart::ReceiveMode::newest >( message ) ;
    return message ;
}

template< class Uart >
typename Camera< Uart >::message_t::Ptr Camera< Uart >::next()
{
    return uart.template receivePtr< Uart::ReceiveMode::next >() ;
}

template< class Uart >
typename Camera< Uart >::message_t::Ptr Camera< Uart >::newest()
{
    return uart.template receivePtr< Uart::ReceiveMode::newest >() ;
}

template< class Uart >
bool Camera< Uart >::stopListeningIT()
{
    return uart.stopListening() ;
}

template< class Uart >
bool Camera< Uart >::listenIT()
{
    return uart.listen() ;
}

template< class Uart >
SensorStatus Camera< Uart >::status()
{
    switch ( uart.status() ){
        case Uart::TransferStatus::running : return SensorStatus::listening ;
        case Uart::TransferStatus::stopped : return SensorStatus::stopped ;
        case Uart::TransferStatus::failed  : return SensorStatus::failed ;
    }
    return SensorStatus::failed ;
}

template< class Uart >
bool Camera< Uart >::recover()
{
    return uart.recover() ;
}

template< class Uart >
bool Camera< Uart >::turnOn()
{
    return uart.listen() ;
}

template< class Uart >
bool Camera< Uart >::turnOff()
{
    return uart.stopListening() ;
}

template< class Uart >
typename Camera< Uart >::eventGroup_t &Camera< Uart >::eventGroup()
{
    return uart.eventGroup() ;
}
