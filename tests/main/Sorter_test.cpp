//#include "../main/Sorter.hpp"
/*
g++ -std=c++23 -g Sorter_test.cpp -o Sorter_test
  -I$(pwd)/../components/libs/etl/include
  -I$IDF_PATH/components/log/include/
  -I$IDF_PATH/components/freertos/config/include/freertos/
  -I$IDF_PATH/components/freertos/FreeRTOS-Kernel/include/freertos/
  -I$GOOGLETEST_PATH/googlemock/include
  -I$GOOGLETEST_PATH/googletest/include
*/
#include "ConceptsConfig.hpp"
#include <magic_enum.hpp>
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "Sorter.hpp"
#include <format>
#include <random>
#include "mocks.hpp"
#include <cmath>
#include <string>
#include <vector>

class SorterTesting : public ::testing::Test {
protected:
    using mockEng = EngMOCK<PlannerMOCK, StepperMOCK, TaskMOCK>;
    using mockEventFlags = EventGroupMOCK<EventGroupHandle_t, EventBits_t>;
    using GenericSorter = Sorter<mockEventFlags, TaskMOCK, mockEng, SensorMOCK, mockEng, SignallingSensorMOCK>;

    /*-----------------------------------------------------------*/

    /* The members below are initialised from top to bottom and use the ones above them, so their
     * order has to stay. */

    EventGroupHandle_t eg{};

    /*-----------------------------------------------------------*/

    /* EVENT FLAGS
     * Every mock is created as an optional, with a reference to it right below. */
    etl::optional<mockEventFlags> tmp_eventFlags = mockEventFlags::create(eg, (BIT_SLIDE_ENGINE_FINISHED | BIT_DISK_ENGINE_FINISHED));
    mockEventFlags& eventFlags = *tmp_eventFlags;

    /*-----------------------------------------------------------*/

    /* SLIDE */
    etl::optional<StepperMOCK> tmp_slideStepper = StepperMOCK::create(0, 0);
    StepperMOCK& slideStepper = *tmp_slideStepper;

    etl::optional<PlannerMOCK> tmp_slidePlanner = PlannerMOCK::create();
    PlannerMOCK& slidePlanner = *tmp_slidePlanner;

    /* EngMOCK uses the references initialised above */
    etl::optional<mockEng> tmp_slideEng = mockEng::create(0, 0, slidePlanner, slideStepper);
    mockEng& slideEng = *tmp_slideEng;

    SensorMOCK slideSensor{};

    /*-----------------------------------------------------------*/

    /* DISKS */
    etl::optional<PlannerMOCK> tmp_disksPlanner = PlannerMOCK::create();
    PlannerMOCK& disksPlanner = *tmp_disksPlanner;

    etl::optional<StepperMOCK> tmp_disksStepper = StepperMOCK::create(0, 0);
    StepperMOCK& disksStepper = *tmp_disksStepper;

    etl::optional<mockEng> tmp_disksEng = mockEng::create(0, 0, disksPlanner, disksStepper);
    mockEng& disksEng = *tmp_disksEng;

    SignallingSensorMOCK disksSensor{};

    /*-----------------------------------------------------------*/

    /* MAIN OBJECT (Sorter)
     * Kept in etl::optional and constructed in the constructor of the fixture, where all references
     * ( e.g. slideEng, disksEng ) are ready. */
    etl::optional< GenericSorter > sorter ;

    /* Cups 60° apart ( 200 steps / revolution ), as in esp_app_main.cpp. */
    static constexpr CupsLayout layout {
        .stepsPerRevolution = 200 ,
        .cups = {{ { "red" , 0 } , { "orange" , 60 } , { "yellow" , 120 } , { "purple" , 180 } , { "green" , 240 } }} ,
        .unknownDegrees = 300 ,
    };

    /* 10 holes, 20 steps apart, as in esp_app_main.cpp. */
    static constexpr DisksLayout disks { .stepsPerRevolution = 200 , .holes = 10 };

    SorterTesting() {
        /* The Sorter is constructed in place */
        sorter.emplace( eventFlags, slideEng, slideSensor, disksEng, disksSensor, layout, disks );

        /* The engines start before and after the homing. This is outside the order of the tests, unless
         * a test checks start() itself. */
        ON_CALL( engMockImpl , start() ).WillByDefault( testing::Return( true ) );
        EXPECT_CALL( engMockImpl , start() ).Times( testing::AnyNumber() );
    }

    /* Runs the task function as the Sorter bound it (the task is private, the fixture is a friend). */
    void runTask() { sorter->sortingTask.runEntry(); }
    TaskMOCK::Execution &execution() { return sorter->sortingTask.execution; }

    /* Ready calibration of the disks, for tests of the sorting alone. */
    void setCalibration( const double flush , const double fetch ) { sorter->calibration = DisksCalibration{ .measuredFlush = flush , .flush = flush , .fetch = fetch }; }

    static constexpr uint32_t EQUAL_MESSAGES { GenericSorter::EQUAL_MESSAGES };

    /* Reading of the chamber: a wait until the disks stand still, the old signal cleared and several equal
     * messages of the camera. For use inside InSequence. */
    void expectChamberRead( const SignallingSensorMOCK::message_t &message ) {
        using DisksEvents = EventGroupMockImpl<DummyGroup, DummyMember>;
        DisksEvents &events = eventGroupMockImpl<DummyGroup, DummyMember>;
        EXPECT_CALL( staticMethodsTaskMOCK , waitMS( testing::_ ) );
        EXPECT_CALL( events , waitBits( SignallingSensorMOCK::inputDetectedBit , 0 ) ).WillOnce( testing::Return( true ) );
        for ( uint32_t i { 0 } ; i < EQUAL_MESSAGES ; ++i ) {
            EXPECT_CALL( events , waitBits( SignallingSensorMOCK::inputDetectedBit , testing::Gt( 0u ) ) ).WillOnce( testing::Return( true ) );
            EXPECT_CALL( disksSensor , getSample() ).WillOnce( testing::Return( message ) );
        }
    }

    void TearDown() override {
        testing::Mock::VerifyAndClearExpectations(&engMockImpl);
        testing::Mock::VerifyAndClearExpectations(&taskMockImpl);
        testing::Mock::VerifyAndClearExpectations(&staticMethodsTaskMOCK);
        testing::Mock::VerifyAndClearExpectations(&eventGroupMockImpl<EventGroupHandle_t, EventBits_t>);
        testing::Mock::VerifyAndClearExpectations(&eventGroupMockImpl<DummyGroup, DummyMember>);
    }
};

inline std::ostream& operator<<(std::ostream& os, const sorterErrFlags& flags) {
    /* rawMask is printed as a hexadecimal number, so its bits are easy to read */
    constexpr auto names = magic_enum::enum_names< ErrCode >() ;

    if ( !static_cast<uint16_t>( flags.rawMask ) ){
        os << " ErrCode::OK " <<  std::endl ;
    }
    for ( auto i{0} ; i < 32 ; ++i){
        if ( static_cast<uint16_t>( flags.rawMask ) & ( 1 << i) ){
            os << "ErrCode::" << names[i] << std::endl  ;
        }
    }
    return os;
}

using SlideHomingTest = SorterTesting ;
using DisksHomingTest = SorterTesting ;
using SortingSingleCandyTest = SorterTesting ; 
using startSortingTest = SorterTesting ; 
using sortSingleCandyTEST = SorterTesting ;
using ::testing::_;
using ::testing::Return;

TEST_F( sortSingleCandyTEST , HappyPath){
    setCalibration( 9 , 11 );
    testing::InSequence seq ;

    EXPECT_CALL( engMockImpl , moveImpl( moveBlock_t{ 11 } , testing::_, testing::_)).Times(1);

    expectChamberRead( SignallingSensorMOCK::messageOf( "red\n" ) );

    EXPECT_CALL( engMockImpl , moveToCupImpl( layout.positionOf( "red" ) , testing::_, testing::_)).Times(1) ;

    EXPECT_CALL( engMockImpl , moveImpl( moveBlock_t{ 9 } , testing::_, testing::_)).Times(1) ;

    auto result = sorter->sortSingleCandy() ; 

    EXPECT_EQ( result , ErrCode::OK ) ;



}

/* Empty message - the camera sent only the end of a line. */
TEST_F( sortSingleCandyTEST , EmptyMessageGoesToUnknownCup ){
    setCalibration( 10 , 10 );
    testing::InSequence seq ;
    EXPECT_CALL( engMockImpl , moveImpl( testing::_ , testing::_, testing::_));
    expectChamberRead( SignallingSensorMOCK::message_t{} );
    EXPECT_CALL( engMockImpl , moveToCupImpl( layout.unknownPosition() , testing::_, testing::_)).Times(1) ;
    EXPECT_CALL( engMockImpl , moveImpl( testing::_ , testing::_, testing::_));

    EXPECT_EQ( sorter->sortSingleCandy() , ErrCode::OK ) ;
}

/* Without a calibration the turns of the disks are unknown: nothing moves. */
TEST_F( sortSingleCandyTEST , withoutCalibrationNothingMoves ){
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) ).Times( 0 );
    EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) ).Times( 0 );
    EXPECT_EQ( sorter->sortSingleCandy() , ErrCode::calibration ) ;
}

/* The camera is silent: the candy stays in the chamber and isn't sorted by an old colour. */
TEST_F( sortSingleCandyTEST , silentCameraKeepsCandyInChamber ){
    setCalibration( 10 , 10 );
    EXPECT_CALL( staticMethodsTaskMOCK , waitMS( _ ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) ).Times( 1 );
    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( _ , _ ) ).WillRepeatedly( Return( false ) );
    EXPECT_CALL( disksSensor , getSample() ).Times( 0 );
    EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) ).Times( 0 );
    EXPECT_EQ( sorter->sortSingleCandy() , ErrCode::disksSensor ) ;
}

/* Layout of the cups as in esp_app_main.cpp ( 200 steps / revolution , 60° apart ). */
static constexpr CupsLayout testLayout {
    .stepsPerRevolution = 200 ,
    .cups = {{ { "red" , 0 } , { "orange" , 60 } , { "yellow" , 120 } , { "purple" , 180 } , { "green" , 240 } }} ,
    .unknownDegrees = 300 ,
};

/* Every colour has its own cup: the position in motor steps, red at position 0. */
TEST( CupsLayoutTest , EveryColorHasItsOwnCup ){
    const char *colors[] { "red" , "orange" , "yellow" , "purple" , "green" } ;
    for ( size_t i { 0 } ; i < CupsLayout::COLOR_CUPS ; ++i )
        EXPECT_DOUBLE_EQ( testLayout.positionOf( colors[ i ] ).steps , i * 200.0 / 6.0 ) << colors[ i ] ;
}

/* Any other text ( also another letter case ) goes to the cup for unknown colours. */
TEST( CupsLayoutTest , OtherTextGoesToUnknownCup ){
    EXPECT_DOUBLE_EQ( testLayout.unknownPosition().steps , 500.0 / 3.0 ) ;
    for ( const auto color : { "blue" , "Brown " , "unknown" , "" , "re" , "redd" , "Red" , "0" } )
        EXPECT_EQ( testLayout.positionOf( color ) , testLayout.unknownPosition() ) << color ;
}

/* The steps per revolution scale the positions ( e.g. microsteps 1/2 ). */
TEST( CupsLayoutTest , StepsPerRevolutionScales ){
    constexpr CupsLayout halfSteps {
        .stepsPerRevolution = 400 ,
        .cups = {{ { "red" , 0 } , { "orange" , 60 } , { "yellow" , 120 } , { "purple" , 180 } , { "green" , 240 } }} ,
        .unknownDegrees = 300 ,
    };
    EXPECT_DOUBLE_EQ( halfSteps.positionOf( "purple" ).steps , 200.0 ) ;
    EXPECT_DOUBLE_EQ( halfSteps.unknownPosition().steps , 1000.0 / 3.0 ) ;
}

/* The homing spins without end, a cup at position 0 is a normal move. */
TEST( CupsLayoutTest , SpinForeverIsInfinite ){
    EXPECT_TRUE( std::isinf( spinForever.steps ) ) ;
    EXPECT_FALSE( std::isinf( testLayout.positionOf( "red" ).steps ) ) ;
}

TEST_F( startSortingTest , HappyPath){
    testing::InSequence sq ;
    EXPECT_CALL( taskMockImpl ,   start() ).Times(1);

    sorter->startSorting() ;
}


/* The homing turns the disks sensor off, listenIT() turns it on again before every candy ( no effect when
 * it already runs ). Both runs are in one test, because the homing is made only once per program: this
 * test has to be the first one that runs the task. */
TEST_F( startSortingTest , disksSensorListensAgainAfterHoming ){
    setCalibration( 10 , 10 );
    testing::InSequence sq ;

    /* 1st run: homing, the sensor turned on again, one candy */
    EXPECT_CALL( slideSensor , listenIT() ).WillOnce( Return( true ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( (eventGroupMockImpl<SlideDummyGroup, SlideDummyMember>) , waitBits( _ , _ ) ).WillOnce( Return( true ) );
    EXPECT_CALL( engMockImpl , stop() ).WillOnce( Return( true ) );
    EXPECT_CALL( slideSensor , stopListeningIT() ).WillOnce( Return( true ) );

    EXPECT_CALL( disksSensor , listenIT() ).WillOnce( Return( true ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( _ , _ ) ).WillOnce( Return( true ) );
    EXPECT_CALL( engMockImpl , stop() ).WillOnce( Return( true ) );
    EXPECT_CALL( disksSensor , stopListeningIT() ).WillOnce( Return( true ) );

    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( false ) );
    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( SignallingSensorMOCK::transferFailedBit , 0 ) ).WillOnce( Return( false ) );
    EXPECT_CALL( disksSensor , listenIT() ).WillOnce( Return( true ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    expectChamberRead( SignallingSensorMOCK::messageOf( "green\n" ) );
    EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( true ) );

    /* 2nd run: no homing; at the second candy the sensor doesn't turn on, which ends the
     * sorting */
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( false ) );
    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( SignallingSensorMOCK::transferFailedBit , 0 ) ).WillOnce( Return( false ) );
    EXPECT_CALL( disksSensor , listenIT() ).WillOnce( Return( true ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    expectChamberRead( SignallingSensorMOCK::messageOf( "red\n" ) );
    EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( false ) );
    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( SignallingSensorMOCK::transferFailedBit , 0 ) ).WillOnce( Return( false ) );
    EXPECT_CALL( disksSensor , listenIT() ).WillOnce( Return( false ) );

    runTask() ;
    EXPECT_EQ( sorter->getStatus() , ErrCode::OK ) ;

    runTask() ;
    EXPECT_EQ( sorter->getStatus() , ErrCode::disksSensor ) ;
}

/* Camera failures in the sorting loop: the UART retries and reinstalls the driver by itself, the Sorter
 * only sees that it gave up ( transferFailedBit ). The homing was made in the previous test. */
using CameraFailuresTest = SorterTesting ;

/* The UART gave up: the sorting ends before the candy, nothing is sorted. */
TEST_F( CameraFailuresTest , gaveUpCameraStopsSorting ){
    setCalibration( 10 , 10 );
    testing::InSequence sq ;
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( false ) );
    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( SignallingSensorMOCK::transferFailedBit , 0 ) ).WillOnce( Return( true ) );
    EXPECT_CALL( disksSensor , listenIT() ).Times( 0 );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) ).Times( 0 );

    runTask() ;
    EXPECT_EQ( sorter->getStatus() , ErrCode::disksSensor ) ;
}

/* The camera works: the candy goes to its cup. */
TEST_F( CameraFailuresTest , workingCameraSortsCandy ){
    setCalibration( 10 , 10 );
    testing::InSequence sq ;
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( false ) );
    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( SignallingSensorMOCK::transferFailedBit , 0 ) ).WillOnce( Return( false ) );
    EXPECT_CALL( disksSensor , listenIT() ).WillOnce( Return( true ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    expectChamberRead( SignallingSensorMOCK::messageOf( "yellow\n" ) );
    EXPECT_CALL( engMockImpl , moveToCupImpl( layout.positionOf( "yellow" ) , _ , _ ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( true ) );

    runTask() ;
    EXPECT_EQ( sorter->getStatus() , ErrCode::OK ) ;
}

/* Start-up sequence after the homing: the turns of the disks are measured on a model of the feeder. */
class DisksCalibrationTest : public SorterTesting {
protected:
    /* Disks with 10 holes and the chamber. A candy falls in at step `appearsAt` of every pitch ( 20 steps )
     * and falls out `flushTurn` steps later. The lower hole closes only `closesAfter` steps after the
     * candy fell in: if the disks stop earlier, the candy drops straight through, unseen. */
    struct Feeder {
        long position { 0 };
        long appearsAt { 7 };
        long flushTurn { 10 };
        long closesAfter { 2 };
        long earlyFirst { 0 };                  /* the first candy falls out this many steps earlier */
        long lag { 5 };                         /* steps the disks still make after stop() */
        bool spinning { false };                /* endless spin, one step per message of the camera */
        size_t next { 0 };
        std::vector< std::string > candies;     /* colours of the next candies, after them the funnel is empty */
        std::string chamber;                    /* empty text - empty chamber */
        double cup { -1 };                      /* position of the slide */
        std::vector< std::pair< std::string , double > > dropped;   /* colour and cup */
        size_t fellThrough { 0 };

        void turn( const long steps ) {
            advance( steps );
            const long stoppedAt = ( ( position - appearsAt ) % 20 + 20 ) % 20;
            const bool stuck { flushTurn > 20 };
            if ( stoppedAt < closesAfter && !stuck && !chamber.empty() ) { ++fellThrough; chamber.clear(); }
        }
        void stop() {
            if ( spinning ) turn( lag );
            spinning = false;
        }
        void advance( const long steps ) {
            for ( long i { 0 } ; i < steps ; ++i ) {
                ++position;
                const long inPitch = ( ( position - appearsAt ) % 20 + 20 ) % 20;
                if ( inPitch == 0 && next < candies.size() ) chamber = candies[ next++ ];
                const long flush = dropped.empty() && fellThrough == 0 ? flushTurn - earlyFirst : flushTurn;
                if ( inPitch != flush || chamber.empty() ) continue;
                if ( spinning ) { ++fellThrough; chamber.clear(); }     /* fell out before the disks stopped */
                else { dropped.emplace_back( chamber , cup ); chamber.clear(); }
            }
        }
        /* Purple stands for a colour the camera doesn't recognise: "unknown", as for an empty chamber. */
        std::string seen() const { return chamber.empty() || chamber == "purple" ? "unknown" : chamber; }
    } feeder;

    int silentAfter { -1 };     /* the camera goes silent after this many messages, -1 - never */
    int stopAfter { -1 };       /* the task is asked to stop at this check ( reported once, like Mission ), -1 - never */
    double totalTurn { 0 };
    int moves { 0 };            /* moves of the disks */
    int movesAtStop { -1 };     /* moves made before the request to stop, -1 - no request */

    void SetUp() override {
        EXPECT_CALL( staticMethodsTaskMOCK , waitMS( _ ) ).Times( testing::AnyNumber() );
        EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) ).Times( testing::AnyNumber() )
            .WillRepeatedly( [ this ]( const moveBlock_t &move , const moveInfo_t , const int ) {
                EXPECT_FALSE( feeder.spinning ) << "a move during the endless spin";
                ++moves;
                if ( std::isinf( move.steps ) ) {
                    EXPECT_DOUBLE_EQ( move.traversalSpeed , disks.searchSpeed() );
                    feeder.spinning = true;
                    return;
                }
                totalTurn += move.steps;
                feeder.turn( std::lround( move.steps ) );
            } );
        EXPECT_CALL( engMockImpl , stop() ).Times( testing::AnyNumber() )
            .WillRepeatedly( [ this ] { feeder.stop(); return true; } );
        EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) ).Times( testing::AnyNumber() )
            .WillRepeatedly( [ this ]( const moveBlock_t &move , const moveInfo_t , const int ) { feeder.cup = move.steps; } );
        EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( _ , _ ) ).Times( testing::AnyNumber() )
            .WillRepeatedly( [ this ]( const uint32_t bits , const uint32_t delay ) {
                if ( bits == SignallingSensorMOCK::transferFailedBit ) return false;
                if ( delay == 0 ) return true;
                if ( totalTurn > 5000 ) return false;       /* limit, so the test always ends */
                if ( feeder.spinning ) { feeder.advance( 1 ); ++totalTurn; }
                return silentAfter < 0 || silentAfter-- > 0;
            } );
        EXPECT_CALL( disksSensor , getSample() ).Times( testing::AnyNumber() )
            .WillRepeatedly( [ this ] { return SignallingSensorMOCK::messageOf( feeder.seen().c_str() ); } );
        EXPECT_CALL( execution() , stopRequested() ).Times( testing::AnyNumber() )
            .WillRepeatedly( [ this ] {
                const bool stop = stopAfter >= 0 && stopAfter-- == 0;
                if ( stop ) movesAtStop = moves;
                return stop;
            } );
    }

    /* The disks never stay in motion, also after an error and after a request to stop. */
    void TearDown() override {
        EXPECT_FALSE( feeder.spinning );
        SorterTesting::TearDown();
    }

    sorterErrFlags calibrate() { return sorter->calibrateDisks( execution() ); }
};

/* From every start angle of the disks, for holes a little further or closer, for a fast and a slow camera
 * and for a first candy that falls out early: after the calibration a candy lies in the chamber, no later
 * one drops straight through or lands in another cup. */
TEST_F( DisksCalibrationTest , worksFromEveryStartAngle ){
    for ( const long flushTurn : { 10 , 11 , 12 } ) for ( const long lag : { 3 , 5 , 8 } ) for ( const long earlyFirst : { 0 , 1 , 3 } ) for ( long start { 0 } ; start < 20 ; ++start ) {
        SCOPED_TRACE( "start " + std::to_string( start ) + " , flushTurn " + std::to_string( flushTurn ) + " , lag " + std::to_string( lag ) + " , earlyFirst " + std::to_string( earlyFirst ) );
        feeder = {};
        const char *colors[] { "red" , "green" , "yellow" , "orange" };
        for ( int i { 0 } ; i < 60 ; ++i ) feeder.candies.push_back( colors[ i % 4 ] );
        feeder.flushTurn = flushTurn;
        feeder.lag = lag;
        feeder.earlyFirst = earlyFirst;
        feeder.position = start;
        totalTurn = 0;
        setCalibration( 0 , 0 );

        ASSERT_EQ( calibrate() , ErrCode::OK );
        const auto &measured = sorter->disksCalibration();
        ASSERT_TRUE( measured );
        EXPECT_GE( measured->measuredFlush , 1 );
        EXPECT_LE( measured->measuredFlush , disks.longestFlush() );
        EXPECT_DOUBLE_EQ( measured->flush , 10 );
        EXPECT_DOUBLE_EQ( measured->fetch , 10 );
        EXPECT_FALSE( feeder.chamber.empty() );

        const size_t lostBefore { feeder.fellThrough } , droppedBefore { feeder.dropped.size() };
        ASSERT_EQ( sorter->sortCandyInChamber() , ErrCode::OK );
        for ( int i { 0 } ; i < 20 ; ++i ) ASSERT_EQ( sorter->sortSingleCandy() , ErrCode::OK );
        EXPECT_EQ( feeder.fellThrough , lostBefore );
        EXPECT_EQ( feeder.dropped.size() , droppedBefore + 21 );
        for ( const auto &[ color , cup ] : feeder.dropped ) EXPECT_DOUBLE_EQ( cup , layout.positionOf( color.c_str() ).steps );
    }
}

/* The candy is one step away from falling in: the disks make this step and stop at once. */
TEST_F( DisksCalibrationTest , stopsAtTheFirstCandy ){
    feeder.position = 6;
    feeder.candies = { "red" , "green" };

    ASSERT_EQ( calibrate() , ErrCode::OK );
    /* 1 step to the candy, 5 to stop, 5 slow ones until it falls out, the quick turn. */
    EXPECT_EQ( feeder.position , 6 + 1 + 5 + 5 + 14 );
    EXPECT_EQ( feeder.chamber , "green" );
}

/* The camera sees the candy so late that each one falls out before the disks stop: an error, the funnel isn't emptied. */
TEST_F( DisksCalibrationTest , tooSlowCameraFails ){
    for ( int i { 0 } ; i < 30 ; ++i ) feeder.candies.push_back( "red" );
    feeder.lag = 13;

    EXPECT_EQ( calibrate() , ErrCode::calibration );
    EXPECT_FALSE( sorter->disksCalibration() );
    EXPECT_EQ( feeder.next , 8u );
}

/* The engine doesn't stop: nothing else moves. */
TEST_F( DisksCalibrationTest , engineThatDoesntStopFails ){
    feeder.candies = { "red" , "green" };
    EXPECT_CALL( engMockImpl , stop() ).WillOnce( [ this ] { feeder.stop(); return false; } );

    EXPECT_EQ( calibrate() , ErrCode::disksEngine );
    EXPECT_EQ( moves , 1 );
}

/* A candy left in the chamber goes to its cup before the measurement, the ones of the measurement too. */
TEST_F( DisksCalibrationTest , candyLeftInChamberIsSortedFirst ){
    feeder.position = 9;
    feeder.chamber = "yellow";
    feeder.candies = { "green" , "red" };

    ASSERT_EQ( calibrate() , ErrCode::OK );
    ASSERT_EQ( feeder.dropped.size() , 2u );
    EXPECT_EQ( feeder.dropped[ 0 ] , std::make_pair( std::string{ "yellow" } , layout.positionOf( "yellow" ).steps ) );
    EXPECT_EQ( feeder.dropped[ 1 ] , std::make_pair( std::string{ "green" } , layout.positionOf( "green" ).steps ) );
    EXPECT_EQ( feeder.chamber , "red" );
}

/* After the quick turn there is a candy the camera doesn't recognise: the chamber looks empty, so the
 * measurement is repeated with the next candies. */
TEST_F( DisksCalibrationTest , unseenCandyRepeatsTheMeasurement ){
    feeder.candies = { "red" , "purple" , "green" , "yellow" , "orange" };

    ASSERT_EQ( calibrate() , ErrCode::OK );
    ASSERT_TRUE( sorter->disksCalibration() );
    ASSERT_EQ( feeder.dropped.size() , 2u );
    EXPECT_EQ( feeder.dropped[ 0 ].first , "red" );
    EXPECT_EQ( feeder.dropped[ 1 ].first , "green" );
    EXPECT_EQ( feeder.fellThrough , 1u );       /* the purple one fell out during the search */
    EXPECT_EQ( feeder.chamber , "yellow" );
}

/* Every second one is unseen: no attempt shows the next candy. */
TEST_F( DisksCalibrationTest , neverOnePitchFails ){
    for ( int i { 0 } ; i < 20 ; ++i ) { feeder.candies.push_back( "red" ); feeder.candies.push_back( "purple" ); }

    EXPECT_EQ( calibrate() , ErrCode::calibration );
    EXPECT_FALSE( sorter->disksCalibration() );
}

/* A stuck candy: the disks don't turn forever. */
TEST_F( DisksCalibrationTest , stuckCandyFails ){
    feeder.chamber = "red";
    feeder.flushTurn = 100;

    EXPECT_EQ( calibrate() , ErrCode::calibration );
    EXPECT_DOUBLE_EQ( totalTurn , 40 );
}

TEST_F( DisksCalibrationTest , silentCameraFails ){
    feeder.candies = { "red" , "green" };
    silentAfter = 20;

    EXPECT_EQ( calibrate() , ErrCode::disksSensor );
    EXPECT_FALSE( sorter->disksCalibration() );
}

/* An empty funnel: the disks spin until the task is asked to stop, this is not an error. */
TEST_F( DisksCalibrationTest , emptyFunnelWaitsUntilStopped ){
    stopAfter = 300;

    EXPECT_EQ( calibrate() , ErrCode::OK );
    EXPECT_FALSE( sorter->disksCalibration() );
    EXPECT_EQ( moves , 1 );             /* one endless spin */
    EXPECT_EQ( totalTurn , 300 );
}

/* The request to stop comes once and at any moment, the disks don't move after it. */
TEST_F( DisksCalibrationTest , stopIsNeverLost ){
    for ( int after { 0 } ; after < 40 ; ++after ) {
        moves = 0;
        movesAtStop = -1;
        feeder = {};
        feeder.position = 9;
        feeder.chamber = "yellow";
        feeder.candies = { "green" , "red" , "orange" };
        totalTurn = 0;
        stopAfter = after;

        EXPECT_EQ( calibrate() , ErrCode::OK ) << after;
        if ( !sorter->disksCalibration() ) EXPECT_EQ( moves , movesAtStop ) << after;
        else { EXPECT_GE( stopAfter , 0 ) << after; break; }    /* finished earlier, before the request */
    }
    EXPECT_TRUE( sorter->disksCalibration() );
}

/* The whole task after the homing ( made in the previous tests ): the calibration, then every candy goes
 * to its cup and the disks stay aligned with the holes. */
TEST_F( DisksCalibrationTest , sortingAfterCalibrationHitsEveryCup ){
    const char *colors[] { "red" , "green" , "yellow" , "orange" , "blue" };
    for ( int i { 0 } ; i < 100 ; ++i ) feeder.candies.push_back( colors[ ( i * 7 + i / 5 ) % 5 ] );
    feeder.position = 13;
    EXPECT_CALL( disksSensor , listenIT() ).WillRepeatedly( Return( true ) );
    stopAfter = 120;

    runTask();

    EXPECT_EQ( sorter->getStatus() , ErrCode::OK );
    ASSERT_GT( feeder.dropped.size() , 50u );
    for ( size_t i { 0 } ; i < feeder.dropped.size() ; ++i ) {
        EXPECT_DOUBLE_EQ( feeder.dropped[ i ].second , layout.positionOf( feeder.dropped[ i ].first.c_str() ).steps ) << i;
    }
    /* every candy of the funnel is counted, at most two dropped through during the search for the first one */
    EXPECT_EQ( feeder.dropped.size() + feeder.fellThrough , feeder.next );
    EXPECT_LE( feeder.fellThrough , 2u );
}

/* An engine that doesn't start ends the homing. */
TEST_F( SlideHomingTest , engineThatDoesntStartFailsHoming ){
    EXPECT_CALL( engMockImpl , start() ).WillOnce( Return( false ) );
    EXPECT_CALL( slideSensor , listenIT() ).Times( 0 );
    EXPECT_EQ( sorter->homingSlide() , ErrCode::slideEngine ) ;
}

TEST_F( DisksHomingTest , engineThatDoesntStartFailsHoming ){
    EXPECT_CALL( engMockImpl , start() ).WillOnce( Return( false ) );
    EXPECT_CALL( disksSensor , listenIT() ).Times( 0 );
    EXPECT_EQ( sorter->homingDisks() , ErrCode::disksEngine ) ;
}

TEST_F( DisksHomingTest  , sensorDONTDetectsUnder5thAttempts ){
    testing::InSequence sq ;

    EXPECT_CALL( disksSensor , listenIT() ).Times(1).WillOnce( testing::Return( true ));

    EXPECT_CALL( engMockImpl , moveImpl( testing::_ , testing::_ , testing::_ ) ).Times(1);

    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( SignallingSensorMOCK::inputDetectedBit , SignallingSensorMOCK::eventGroup_t::MAX_DELAY ) )
        .WillRepeatedly( testing::Return( false )) ;
    EXPECT_CALL( engMockImpl , stop() ).Times(1).WillOnce( testing::Return( true )); 

    
    auto result = sorter->homingDisks() ;

    EXPECT_EQ( result , ErrCode::eventGroup ) ;  

}  


TEST_F( SlideHomingTest , sensorDONTDetectsUnder5thAttempts ){

    testing::InSequence sq ;
    EXPECT_CALL( slideSensor , listenIT() ).Times(1).WillOnce( testing::Return( true ));

    EXPECT_CALL( engMockImpl , moveImpl( testing::_ , testing::_ , testing::_ ) ).Times(1);

    EXPECT_CALL( (eventGroupMockImpl<SlideDummyGroup, SlideDummyMember>) , waitBits( SensorMOCK::obstructionDetected , SensorMOCK::eventGroup_t::MAX_DELAY ) )
        .WillRepeatedly( testing::Return( false )) ;
    
    EXPECT_CALL( engMockImpl , stop() ).Times(1).WillOnce( testing::Return( true )); 


    
    auto result = sorter->homingSlide() ;

    EXPECT_EQ( result , ErrCode::eventGroup );
}

TEST_F( DisksHomingTest  , sensorDetectsUnder5thAttempts ){
    testing::InSequence sq ;

    EXPECT_CALL( disksSensor , listenIT() ).Times(1).WillOnce( testing::Return( true ));

    EXPECT_CALL( engMockImpl , moveImpl( testing::_ , testing::_ , testing::_ ) ).Times(1);

    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( SignallingSensorMOCK::inputDetectedBit , SignallingSensorMOCK::eventGroup_t::MAX_DELAY ) )
        .WillOnce( testing::Return( false ))
        .WillOnce( testing::Return( false ))
        .WillOnce( testing::Return( true ))
        .WillRepeatedly( testing::Return( false )) ;
    

    EXPECT_CALL( engMockImpl , stop() ).Times(1).WillOnce( testing::Return( true ));

    EXPECT_CALL( disksSensor , stopListeningIT() ).Times(1).WillOnce( testing::Return( true ));
    
    auto result = sorter->homingDisks() ;

    EXPECT_EQ( result , ErrCode::OK ) ;  

}  


TEST_F( SlideHomingTest , sensorDetectsUnder5thAttempts ){

    testing::InSequence sq ;
    EXPECT_CALL( slideSensor , listenIT() ).Times(1).WillOnce( testing::Return( true ));

    EXPECT_CALL( engMockImpl , moveImpl( testing::_ , testing::_ , testing::_ ) ).Times(1);

    EXPECT_CALL( (eventGroupMockImpl<SlideDummyGroup, SlideDummyMember>) , waitBits( SensorMOCK::obstructionDetected , SensorMOCK::eventGroup_t::MAX_DELAY ) )
        .WillOnce( testing::Return( false ))
        .WillOnce( testing::Return( false ))
        .WillOnce( testing::Return( true ))
        .WillRepeatedly( testing::Return( false )) ;
    

    EXPECT_CALL( engMockImpl , stop() ).Times(1).WillOnce( testing::Return( true ));

    EXPECT_CALL( slideSensor , stopListeningIT() ).Times(1).WillOnce( testing::Return( true ));


    
    auto result = sorter->homingSlide() ;

    EXPECT_EQ( result , ErrCode::OK ) ;

}






