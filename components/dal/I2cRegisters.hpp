#pragma once

#include <cstdint>
#include "driver/i2c_master.h"
#include "etl/array.h"
#include "etl/span.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "RegistersConcept.hpp"

/**
 * Registers of one device on its own I2C bus, for Tcs34725 or any other sensor with 8-bit registers.
 *
 * Example usage:
 * @code{c}
 * I2cRegisters registers { I2C_NUM_0 , GPIO_NUM_21 , GPIO_NUM_22 , 0x29 } ;
 * if ( registers.open() ) registers.write( 0x80 , 0x01 ) ;
 * @endcode
 */
class I2cRegisters
{
public:
    /**
     * Keeps the settings, see open().
     *
     * @param p_port I2C port.
     * @param p_sda SDA pin.
     * @param p_scl SCL pin.
     * @param p_address 7-bit address of the device.
     */
    I2cRegisters( const i2c_port_num_t p_port , const gpio_num_t p_sda , const gpio_num_t p_scl , const uint8_t p_address )
        : port( p_port ) , sda( p_sda ) , scl( p_scl ) , address( p_address ) {}

    ~I2cRegisters(){
        if ( device ) i2c_master_bus_rm_device( device ) ;
        if ( bus )    i2c_del_master_bus( bus ) ;
    }

    I2cRegisters( const I2cRegisters & ) = delete ;
    I2cRegisters &operator=( const I2cRegisters & ) = delete ;

    /**
     * Opens the bus. Does nothing when it is open.
     *
     * @return true if the bus is open. It doesn't tell whether the device answers.
     */
    bool open(){
        if ( !bus ){
            i2c_master_bus_config_t config {} ;
            config.i2c_port          = port ;
            config.sda_io_num        = sda ;
            config.scl_io_num        = scl ;
            config.clk_source        = I2C_CLK_SRC_DEFAULT ;
            config.glitch_ignore_cnt = 7 ;
            config.flags.enable_internal_pullup = true ;
            if ( i2c_new_master_bus( &config , &bus ) != ESP_OK ) return false ;
        }
        if ( !device ){
            i2c_device_config_t config {} ;
            config.dev_addr_length = I2C_ADDR_BIT_LEN_7 ;
            config.device_address  = address ;
            config.scl_speed_hz    = SPEED_HZ ;
            if ( i2c_master_bus_add_device( bus , &config , &device ) != ESP_OK ) return false ;
        }
        return true ;
    }

    /**
     * Writes one register.
     *
     * @param reg Address of the register.
     * @param value Value to write.
     *
     * @return true if the device took it.
     */
    bool write( const uint8_t reg , const uint8_t value ){
        const etl::array< uint8_t , 2 > data { reg , value } ;
        return device && i2c_master_transmit( device , data.data() , data.size() , TIMEOUT_MS ) == ESP_OK ;
    }

    /**
     * Reads registers.
     *
     * @param reg Address of the first one.
     * @param data Filled with the values.
     *
     * @return true if the device sent all of them.
     */
    bool read( const uint8_t reg , const etl::span< uint8_t > data ){
        return device && i2c_master_transmit_receive( device , &reg , 1 , data.data() , data.size() , TIMEOUT_MS ) == ESP_OK ;
    }

    /**
     * Blocks the calling task.
     *
     * @param ms Time to wait, in milliseconds.
     */
    static void waitMS( const uint32_t ms ) { vTaskDelay( pdMS_TO_TICKS( ms ) ) ; }

private:
    static constexpr uint32_t SPEED_HZ { 100000 } ;     /* slow, for wires of any length in the machine */
    static constexpr int TIMEOUT_MS    { 50 } ;

    const i2c_port_num_t port ;
    const gpio_num_t sda , scl ;
    const uint8_t address ;
    i2c_master_bus_handle_t bus { nullptr } ;
    i2c_master_dev_handle_t device { nullptr } ;
};

static_assert( RegistersConcept< I2cRegisters > ) ;
