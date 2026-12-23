#pragma once

#include <cstdint>

#define SORTER_ERR_FLAGS_FUNCTION_GENERATOR(X) \
    X(busy,        0) \
    X(slideEngine, 1) \
    X(disksEngine, 2) \
    X(slideSensor, 3) \
    X(disksSensor, 4) \
    X(homingDisks, 5) \
    X(homingSlide, 6) \
    X(eventGroup,  7) \
    X(calibration, 8)

#define GENERATE_ENUM_MEMBER(name, bit) name = (1 << bit),

/**
 * Error codes, one bit per peripheral or step that failed. Combine them with operator|.
 */
enum class  ErrCode : uint16_t {
    
    OK          = 0 ,
    SORTER_ERR_FLAGS_FUNCTION_GENERATOR( GENERATE_ENUM_MEMBER)
    MAX 
};
#define GENERATE_STRUCT_MEMBER(name, bit) uint16_t name : 1;

/**
 * Status of the Sorter: an ErrCode readable as a whole ( rawMask ) or bit by bit. Converts to true
 * when there is an error.
 */
union sorterErrFlags{
    struct{
        SORTER_ERR_FLAGS_FUNCTION_GENERATOR( GENERATE_STRUCT_MEMBER ) 
    };

    ErrCode rawMask ;

    constexpr sorterErrFlags(): rawMask( ErrCode::OK ){}
    /* implicit conversion */
    constexpr sorterErrFlags( ErrCode err ): rawMask( err ){} 

    constexpr   bool operator!=( const ErrCode err)const {
        return rawMask != err ; 
    }
    constexpr  bool operator==( const ErrCode err)const {
        return rawMask == err ; 
    }
    constexpr explicit  operator bool()const {
        return rawMask != ErrCode::OK ;
    }
};

constexpr ErrCode operator|( const  ErrCode a  , const ErrCode b  ){
    return  static_cast< ErrCode >( 
        static_cast< uint16_t>( a ) | static_cast< uint16_t>( b ) ) ;
}
