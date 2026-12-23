/* Implementation of Camera - included by Camera.hpp. */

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
