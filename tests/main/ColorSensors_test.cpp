/* Colour sensors read by the ESP32: the TCS34725 and a custom sensor ( PolledColorSensor ). */
#include <map>
#include <string>
#include <vector>
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "EventGroup.hpp"
#include "Mutex.hpp"
#include "OwnColorSensor.hpp"
#include "PolledColorSensor.hpp"
#include "Tcs34725.hpp"
#include "mocks.hpp"

using ::testing::_;
using ::testing::Return;

namespace {

/* Registers of the chip in the memory of the test: address without the command bits -> value. */
struct FakeChip {
    std::map< uint8_t , uint8_t > registers { { 0x12 , 0x44 } };
    std::vector< std::pair< uint8_t , uint8_t > > writes;
    std::vector< uint32_t > waits;
    bool answers { true };
    bool opens { true };

    void measure( const uint16_t clear , const uint16_t red , const uint16_t green , const uint16_t blue ) {
        registers[ 0x13 ] = 0x01;
        uint8_t address { 0x14 };
        for ( const uint16_t value : { clear , red , green , blue } ) {
            registers[ address++ ] = value & 0xFF;
            registers[ address++ ] = value >> 8;
        }
    }
} chip;

struct FakeRegisters {
    bool open() { return chip.opens; }
    bool write( const uint8_t reg , const uint8_t value ) {
        EXPECT_TRUE( reg & 0x80 ) << "every address goes with the command bit";
        if ( chip.answers ) chip.writes.emplace_back( reg & 0x1F , value );
        return chip.answers;
    }
    bool read( const uint8_t reg , etl::span< uint8_t > data ) {
        EXPECT_TRUE( reg & 0x80 );
        /* Without auto-increment the chip repeats the same register. */
        const bool increment = reg & 0x20;
        for ( size_t i { 0 } ; i < data.size() ; ++i ) data[ i ] = chip.registers[ ( reg & 0x1F ) + ( increment ? i : 0 ) ];
        return chip.answers;
    }
    static void waitMS( const uint32_t ms ) { chip.waits.push_back( ms ); }
};

constexpr etl::array< ColorReference , 4 > references {{
    { "unknown" , 333 , 333 , 333 } ,
    { "red"     , 700 , 150 , 150 } ,
    { "purple"  , 400 , 200 , 400 } ,
    { "green"   , 0 , 0 , 0 } ,           /* not measured */
}};

using Chip = Tcs34725< FakeRegisters >;

}

static_assert( ColorReaderConcept< Chip > );
static_assert( ColorReaderConcept< OwnColorSensor > );
static_assert( SignallingSensorConcept< PolledColorSensor< Chip , TaskMOCK , FreeRTOSEventGroup , FreeRTOSMutex > > );
static_assert( SignallingSensorConcept< PolledColorSensor< OwnColorSensor , TaskMOCK , FreeRTOSEventGroup , FreeRTOSMutex > > );

class Tcs34725Test : public ::testing::Test {
protected:
    void SetUp() override { chip = {}; }
    Chip sensor { references , 60 };
};

/* Power on, a break of at least 2.4 ms, only then the measurement ( datasheet, table 5 ). */
TEST_F( Tcs34725Test , turnOnPowersBeforeMeasuring ){
    ASSERT_TRUE( sensor.turnOn() );
    ASSERT_GE( chip.writes.size() , 2u );
    EXPECT_EQ( chip.writes[ chip.writes.size() - 2 ] , std::make_pair( uint8_t{ 0x00 } , uint8_t{ 0x01 } ) );
    EXPECT_EQ( chip.writes.back() , std::make_pair( uint8_t{ 0x00 } , uint8_t{ 0x03 } ) );
    ASSERT_EQ( chip.waits.size() , 1u );
    EXPECT_GE( chip.waits[ 0 ] , 10u );     /* shorter than a FreeRTOS tick is no break at all */
}

TEST_F( Tcs34725Test , disconnectedSensorDoesntTurnOn ){
    chip.answers = false;
    EXPECT_FALSE( sensor.turnOn() );
    EXPECT_FALSE( sensor.readColor() );
    chip = {};
    chip.opens = false;
    EXPECT_FALSE( sensor.turnOn() );
}

/* The channels have 16 bits, low byte first. The brightness doesn't matter. */
TEST_F( Tcs34725Test , namesTheNearestColorAtAnyBrightness ){
    for ( const uint16_t brightness : { 1 , 3 , 20 } ) {
        chip.measure( 1000 * brightness , 710 * brightness , 145 * brightness , 145 * brightness );
        EXPECT_EQ( *sensor.readColor() , "red" ) << brightness;
        chip.measure( 1000 * brightness , 390 * brightness , 205 * brightness , 405 * brightness );
        EXPECT_EQ( *sensor.readColor() , "purple" ) << brightness;
        chip.measure( 1000 * brightness , 330 * brightness , 335 * brightness , 335 * brightness );
        EXPECT_EQ( *sensor.readColor() , "unknown" ) << brightness;
    }
}

/* A colour far from every reference, darkness and a reference without a measurement ( all 0 ) give "unknown". */
TEST_F( Tcs34725Test , otherColorsAreUnknown ){
    chip.measure( 1000 , 150 , 700 , 150 );
    EXPECT_EQ( *sensor.readColor() , "unknown" );
    chip.measure( 0 , 0 , 0 , 0 );
    EXPECT_EQ( *sensor.readColor() , "unknown" );
}

/* The largest values don't overflow the calculation. */
TEST_F( Tcs34725Test , brightestValuesFit ){
    chip.measure( 65535 , 65535 , 14043 , 14043 );
    EXPECT_EQ( *sensor.readColor() , "red" );
}

TEST_F( Tcs34725Test , unfinishedMeasurementIsAFailure ){
    chip.measure( 1000 , 700 , 150 , 150 );
    chip.registers[ 0x13 ] = 0x00;
    EXPECT_FALSE( sensor.readColor() );
}

/* Common part: a reader controlled by the test. */
struct ScriptedReader {
    static constexpr uint32_t PERIOD_MS { 50 };
    static inline std::vector< etl::optional< etl::string_view > > colors;
    static inline size_t next;
    static inline bool works;
    bool turnOn() { return works; }
    etl::optional< etl::string_view > readColor() { return next < colors.size() ? colors[ next++ ] : etl::nullopt; }
};

class PolledColorSensorTesting : public ::testing::Test {
protected:
    using Sensor = PolledColorSensor< ScriptedReader , TaskMOCK , FreeRTOSEventGroup , FreeRTOSMutex >;
    Sensor sensor;

    void SetUp() override {
        ScriptedReader::colors.clear();
        ScriptedReader::next = 0;
        ScriptedReader::works = true;
        EXPECT_CALL( staticMethodsTaskMOCK , waitMS( _ ) ).Times( testing::AnyNumber() );
    }
    void TearDown() override {
        testing::Mock::VerifyAndClearExpectations( &staticMethodsTaskMOCK );
        testing::Mock::VerifyAndClearExpectations( &taskMockImpl );
    }
    /* Runs the task for `readings` readings. */
    int left { 0 };
    void run( const int readings ) {
        left = readings;
        EXPECT_CALL( sensor.task.execution , stopRequested() ).Times( testing::AtMost( readings + 1 ) )
            .WillRepeatedly( [ this ] { return left-- <= 0; } );
        sensor.task.runEntry();
        testing::Mock::VerifyAndClearExpectations( &sensor.task.execution );
    }
    std::string text() const { const auto m = sensor.getSample(); return { m.value().text , m.writtenBytes() }; }
    bool signalled( const uint32_t bit ) { return sensor.eventGroup().waitBits( bit , 0 ); }
};

TEST_F( PolledColorSensorTesting , everyReadingIsANewMessage ){
    ScriptedReader::colors = { etl::string_view{ "red" } , etl::string_view{ "unknown" } };
    EXPECT_EQ( text() , "" );
    run( 1 );
    EXPECT_TRUE( signalled( Sensor::inputDetectedBit ) );
    EXPECT_EQ( text() , "red" );
    run( 1 );
    EXPECT_TRUE( signalled( Sensor::inputDetectedBit ) );
    EXPECT_EQ( text() , "unknown" );
}

TEST_F( PolledColorSensorTesting , tooLongNameIsCut ){
    ScriptedReader::colors = { etl::string_view{ "0123456789abcdefXYZ" } };
    run( 1 );
    EXPECT_EQ( text() , "0123456789abcdef" );
}

/* Two failures in a row are ignored, the third ends the task and signals the failure. */
TEST_F( PolledColorSensorTesting , givesUpAfterThreeFailuresInARow ){
    ScriptedReader::colors = { etl::nullopt , etl::nullopt , etl::string_view{ "red" } , etl::nullopt , etl::nullopt , etl::string_view{ "green" } };
    run( 6 );
    EXPECT_FALSE( signalled( Sensor::transferFailedBit ) );
    EXPECT_EQ( text() , "green" );

    ScriptedReader::colors = { etl::nullopt , etl::nullopt , etl::nullopt , etl::string_view{ "red" } };
    ScriptedReader::next = 0;
    run( 10 );
    EXPECT_TRUE( signalled( Sensor::transferFailedBit ) );
    EXPECT_EQ( ScriptedReader::next , 3u );
}

/* A task that gave up has to be joined before the next start. A running one is left alone. */
TEST_F( PolledColorSensorTesting , listenStartsOnlyAStoppedSensor ){
    testing::InSequence sequence;
    EXPECT_CALL( taskMockImpl , isRunning() ).WillOnce( Return( false ) );
    EXPECT_CALL( taskMockImpl , join() ).WillOnce( Return( true ) );
    EXPECT_CALL( taskMockImpl , start() ).WillOnce( Return( true ) );
    EXPECT_TRUE( sensor.listenIT() );
    EXPECT_CALL( taskMockImpl , isRunning() ).WillOnce( Return( true ) );
    EXPECT_TRUE( sensor.listenIT() );
}

TEST_F( PolledColorSensorTesting , brokenReaderDoesntStart ){
    ScriptedReader::works = false;
    EXPECT_CALL( taskMockImpl , isRunning() ).WillOnce( Return( false ) );
    EXPECT_CALL( taskMockImpl , join() ).WillOnce( Return( true ) );
    EXPECT_CALL( taskMockImpl , start() ).Times( 0 );
    EXPECT_FALSE( sensor.listenIT() );
}
