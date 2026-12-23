#pragma once

#include <cstdint>
#include <concepts>
#include "etl/array.h"
#include "etl/optional.h"
#include "etl/span.h"
#include "etl/string_view.h"
#include "etl/utility.h"
#include "esp_log.h"

/**
 * One colour as the sensor sees it in the closed chamber: the parts of red, green and blue in 1000
 * ( together about 1000 ), so the brightness doesn't matter. All 0 = not measured yet, never matched.
 */
struct ColorReference {
    etl::string_view name ;
    uint16_t red { 0 } , green { 0 } , blue { 0 } ;

    constexpr bool measured() const { return red || green || blue ; }
};

/**
 * Registers of an I2C device, see I2cRegisters.
 */
template< class T >
concept RegistersConcept = requires( T Registers , const uint8_t address , const uint8_t value , etl::span< uint8_t > data , const uint32_t ms ) {
    { Registers.open() }                  -> std::same_as< bool > ;
    { Registers.write( address , value ) } -> std::same_as< bool > ;
    { Registers.read( address , data ) }  -> std::same_as< bool > ;
    { T::waitMS( ms ) }                   -> std::same_as< void > ;
};

/**
 * TCS34725 colour sensor, a reader for PolledColorSensor ( ColorReaderConcept ). It names a colour
 * by the nearest ColorReference, measured in the machine. Once a second it logs what it sees, copy
 * the numbers of that line into the references.
 *
 * Registers: datasheet TAOS135, August 2012.
 *
 * @param Registers I2C access to the sensor, see RegistersConcept.
 *
 * Example usage:
 * @code{c}
 * Tcs34725< I2cRegisters > sensor { references , 60 , I2C_NUM_0 , sda , scl , 0x29 } ;
 * if ( sensor.turnOn() ) {
 *     vTaskDelay( pdMS_TO_TICKS( sensor.PERIOD_MS ) ) ;
 *     const auto color = sensor.readColor() ;
 * }
 * @endcode
 */
template< RegistersConcept Registers >
class Tcs34725
{
public:
    /* One measurement takes 21 x 2.4 ms and 2.4 ms of preparation. */
    static constexpr uint32_t PERIOD_MS { 60 } ;

    /* Name of an empty chamber and of a colour far from every reference. */
    static constexpr etl::string_view UNKNOWN { "unknown" } ;

    /**
     * Creates the sensor without touching it, see turnOn().
     *
     * @param p_references The colours to tell apart, and the empty chamber under the name
     *   "unknown". The array must outlive the sensor.
     * @param p_tolerance Largest difference to a reference: the differences of red, green and blue
     *   in 1000 added up. A colour further away is "unknown".
     * @param registersArgs Arguments of Registers' constructor.
     */
    template< class... RegistersArgs >
        requires std::constructible_from< Registers , RegistersArgs... >
    Tcs34725( const etl::span< const ColorReference > p_references , const uint32_t p_tolerance , RegistersArgs&&... registersArgs )
        : registers( etl::forward< RegistersArgs >( registersArgs )... ) , references( p_references ) , tolerance( p_tolerance ) {}

    /**
     * Sets the sensor up and starts measuring. The first result is ready after PERIOD_MS.
     *
     * @return false if the sensor doesn't answer.
     */
    bool turnOn(){
        etl::array< uint8_t , 1 > id {} ;
        if ( !registers.open() || !registers.read( COMMAND | ID , id ) ){
            ESP_LOGE( TAG , "no answer - check VIN , GND , SDA and SCL" ) ;
            return false ;
        }
        if ( id[ 0 ] != ID_TCS34725 && id[ 0 ] != ID_TCS34727 ) ESP_LOGW( TAG , "unexpected chip , ID 0x%02x" , id[ 0 ] ) ;

        bool measured { false } ;
        for ( const auto &reference : references ) measured = measured || reference.measured() ;
        if ( !measured ) ESP_LOGW( TAG , "no colour references - every candy is \"unknown\"" ) ;

        if ( !registers.write( COMMAND | ATIME , ATIME_50_MS ) ||
             !registers.write( COMMAND | CONTROL , GAIN_4X ) ||
             !registers.write( COMMAND | ENABLE , POWER_ON ) ) return false ;
        /* At least 2.4 ms between the oscillator and the measurement. */
        Registers::waitMS( WARM_UP_MS ) ;
        return registers.write( COMMAND | ENABLE , POWER_ON | MEASURE ) ;
    }

    /**
     * Reads the last measurement and names its colour.
     *
     * @return Name of the nearest reference, or UNKNOWN. etl::nullopt when the sensor doesn't answer
     *   or has no measurement yet.
     */
    etl::optional< etl::string_view > readColor(){
        /* STATUS and the four channels follow each other: clear, red, green, blue, low byte first. */
        etl::array< uint8_t , 9 > data {} ;
        if ( !registers.read( COMMAND | AUTO_INCREMENT | STATUS , data ) || !( data[ 0 ] & VALID ) ) return etl::nullopt ;

        const auto channel = [ &data ]( const size_t i ) -> uint32_t { return data[ 1 + 2 * i ] | ( data[ 2 + 2 * i ] << 8 ) ; } ;
        const uint32_t clear { channel( 0 ) } , sum { channel( 1 ) + channel( 2 ) + channel( 3 ) } ;

        ColorReference seen { UNKNOWN } ;
        if ( sum ){
            seen.red   = static_cast< uint16_t >( channel( 1 ) * 1000 / sum ) ;
            seen.green = static_cast< uint16_t >( channel( 2 ) * 1000 / sum ) ;
            seen.blue  = static_cast< uint16_t >( channel( 3 ) * 1000 / sum ) ;
            seen.name  = nearest( seen ) ;
        }

        if ( ++readings >= READINGS_PER_LOG ){
            readings = 0 ;
            ESP_LOGI( TAG , "red %u , green %u , blue %u -> %.*s ( brightness %u of %u )" ,
                      static_cast< unsigned >( seen.red ) , static_cast< unsigned >( seen.green ) , static_cast< unsigned >( seen.blue ) ,
                      static_cast< int >( seen.name.size() ) , seen.name.data() ,
                      static_cast< unsigned >( clear ) , static_cast< unsigned >( MAX_COUNT ) ) ;
        }
        return seen.name ;
    }

private:
    static constexpr const char *TAG { "TCS34725" } ;

    /* Every address goes with COMMAND, AUTO_INCREMENT reads the registers after it too. */
    static constexpr uint8_t COMMAND        { 0x80 } , AUTO_INCREMENT { 0x20 } ;
    static constexpr uint8_t ENABLE         { 0x00 } , ATIME { 0x01 } , CONTROL { 0x0F } , ID { 0x12 } , STATUS { 0x13 } ;

    static constexpr uint8_t POWER_ON       { 1u << 0 } , MEASURE { 1u << 1 } ;     /* ENABLE */
    static constexpr uint8_t ATIME_50_MS    { 256 - 21 } ;                          /* 21 x 2.4 ms */
    static constexpr uint8_t GAIN_4X        { 1 } ;                                 /* CONTROL */
    static constexpr uint8_t VALID          { 1u << 0 } ;                           /* STATUS */
    static constexpr uint8_t ID_TCS34725    { 0x44 } , ID_TCS34727 { 0x4D } ;

    static constexpr uint32_t MAX_COUNT        { 21 * 1024 } ;      /* a channel can't count further */
    static constexpr uint32_t WARM_UP_MS       { 20 } ;             /* 2 ticks at 100 Hz */
    static constexpr uint32_t READINGS_PER_LOG { 1000 / PERIOD_MS } ;

    Registers registers ;
    const etl::span< const ColorReference > references ;
    const uint32_t tolerance ;
    uint32_t readings { 0 } ;

    /**
     * Finds the reference nearest to a colour.
     *
     * @param seen The colour.
     *
     * @return Its name, UNKNOWN when none is within the tolerance.
     */
    etl::string_view nearest( const ColorReference &seen ) const {
        const auto difference = []( const uint32_t a , const uint32_t b ) { return a > b ? a - b : b - a ; } ;
        etl::string_view name { UNKNOWN } ;
        uint32_t smallest { tolerance + 1 } ;
        for ( const auto &reference : references ){
            if ( !reference.measured() ) continue ;
            const uint32_t distance { difference( seen.red , reference.red ) + difference( seen.green , reference.green ) + difference( seen.blue , reference.blue ) } ;
            if ( distance < smallest ){
                smallest = distance ;
                name = reference.name ;
            }
        }
        return name ;
    }
};
