//#include "../main/Sorter.hpp"
/*
g++ -std=c++23 -g Sorter_test.cpp -o Sorter_test 
  -I$(pwd)/../components/libs/etl/include 
  -I/home/sourish/esp-idf-v6.0.2/components/log/include/ 
  -I/home/sourish/esp-idf-v6.0.2/components/freertos/config/include/freertos/ 
  -I/home/sourish/esp-idf-v6.0.2/components/freertos/FreeRTOS-Kernel/include/freertos/  
  -I/home/sourish/c++_libs/googletest/googlemock/include 
  -I/home/sourish/c++_libs/googletest/googletest/include 
 g++ -std=c++23 -g Sorter_test.cpp -o Sorter_test -I$(pwd)/../components/libs/etl/include -I/home/sourish/esp-idf-v6.0.2/components/log/include/ -I/home/sourish/esp-idf-v6.0.2/components/freertos/config/include/freertos/ -I/home/sourish/esp-idf-v6.0.2/components/freertos/FreeRTOS-Kernel/include/freertos/ -I/home/sourish/c++_libs/googletest/googlemock/include -I/home/sourish/c++_libs/googletest/googletest/include

  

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

    /* UWAGA: Zmienne poniżej inicjalizują się kaskadowo z góry na dół.
     * Nie zmieniaj ich kolejności, bo wywoła to błąd kompilacji. */

    EventGroupHandle_t eg{};

    /*-----------------------------------------------------------*/

    /* EVENT FLAGS
     * Inicjalizujemy opcjonal dokładnie tak samo jak przez 'auto' w Twoim kodzie,
     * a pod nim od razu tworzymy wygodną referencję. */
    etl::optional<mockEventFlags> tmp_eventFlags = mockEventFlags::create(eg, (BIT_SLIDE_ENGINE_FINISHED | BIT_DISK_ENGINE_FINISHED));
    mockEventFlags& eventFlags = *tmp_eventFlags;

    /*-----------------------------------------------------------*/

    /* SLIDE */
    etl::optional<StepperMOCK> tmp_slideStepper = StepperMOCK::create(0, 0);
    StepperMOCK& slideStepper = *tmp_slideStepper;

    etl::optional<PlannerMOCK> tmp_slidePlanner = PlannerMOCK::create();
    PlannerMOCK& slidePlanner = *tmp_slidePlanner;

    /* EngMOCK używa wygenerowanych referencji, które są już bezpiecznie zainicjalizowane wyżej */
    etl::optional<mockEng> tmp_slideEng = mockEng::create(0, 0, slidePlanner, slideStepper);
    mockEng& slideEng = *tmp_slideEng;

    SensorMOCK slideSensor{}; /* O ile ten Mock ma konstruktor bezargumentowy */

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

    /* GŁÓWNY OBIEKT (Sorter)
     * Możemy przechować go w etl::optional i zbudować dopiero wewnątrz konstruktora,
     * gdzie wszystkie referencje (np. slideEng, disksEng) na pewno są już ustalone. */
    etl::optional< GenericSorter > sorter ;

    /* Kubki co 60° ( 200 kroków / obrót ), jak w esp_app_main.cpp. */
    static constexpr CupsLayout layout {
        .stepsPerRevolution = 200 ,
        .cups = {{ { "red" , 0 } , { "orange" , 60 } , { "yellow" , 120 } , { "purple" , 180 } , { "green" , 240 } }} ,
        .unknownDegrees = 300 ,
    };

    /* 10 otworów co 20 kroków, jak w esp_app_main.cpp. */
    static constexpr DisksLayout disks { .stepsPerRevolution = 200 , .holes = 10 };

    SorterTesting() {
        /* Konstrukcja głównego obiektu Sortera w miejscu */
        sorter.emplace( eventFlags, slideEng, slideSensor, disksEng, disksSensor, layout, disks );

        /* Silniki startują przed homingiem i po nim - poza kolejnością testów, chyba że test
         * sprawdza start() wprost. */
        ON_CALL( engMockImpl , start() ).WillByDefault( testing::Return( true ) );
        EXPECT_CALL( engMockImpl , start() ).Times( testing::AnyNumber() );
    }

    /* Uruchamia funkcję zadania tak, jak związał ją Sorter (zadanie jest prywatne - fixture to friend). */
    void runTask() { sorter->sortingTask.runEntry(); }
    TaskMOCK::Execution &execution() { return sorter->sortingTask.execution; }

    /* Gotowa kalibracja dysków - test sprawdza samo sortowanie. */
    void setCalibration( const double flush , const double fetch ) { sorter->calibration = DisksCalibration{ .firstFetch = 0 , .measuredFlush = flush , .flush = flush , .fetch = fetch }; }

    static constexpr uint32_t EQUAL_MESSAGES { GenericSorter::EQUAL_MESSAGES };

    /* Odczyt komory: chwila na zatrzymanie dysków, skasowanie starego sygnału i kilka zgodnych
     * wiadomości kamery. Używać wewnątrz InSequence. */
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
    /* Wypisujemy rawMask jako liczbę szesnastkową dla łatwego czytania bitów */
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

/* Bez kalibracji nie wiadomo, o ile obrócić dyski - nic się nie rusza. */
TEST_F( sortSingleCandyTEST , withoutCalibrationNothingMoves ){
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) ).Times( 0 );
    EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) ).Times( 0 );
    EXPECT_EQ( sorter->sortSingleCandy() , ErrCode::calibration ) ;
}

/* Kamera milczy - cukierek zostaje w komorze, zamiast trafić do kubka według starego koloru. */
TEST_F( sortSingleCandyTEST , silentCameraKeepsCandyInChamber ){
    setCalibration( 10 , 10 );
    EXPECT_CALL( staticMethodsTaskMOCK , waitMS( _ ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) ).Times( 1 );
    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( _ , _ ) ).WillRepeatedly( Return( false ) );
    EXPECT_CALL( disksSensor , getSample() ).Times( 0 );
    EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) ).Times( 0 );
    EXPECT_EQ( sorter->sortSingleCandy() , ErrCode::disksSensor ) ;
}

/* Układ kubków jak w esp_app_main.cpp ( 200 kroków / obrót , co 60° ). */
static constexpr CupsLayout testLayout {
    .stepsPerRevolution = 200 ,
    .cups = {{ { "red" , 0 } , { "orange" , 60 } , { "yellow" , 120 } , { "purple" , 180 } , { "green" , 240 } }} ,
    .unknownDegrees = 300 ,
};

/* Każdy kolor ma swój kubek: pozycja w krokach silnika, czerwony w pozycji 0. */
TEST( CupsLayoutTest , EveryColorHasItsOwnCup ){
    const char *colors[] { "red" , "orange" , "yellow" , "purple" , "green" } ;
    for ( size_t i { 0 } ; i < CupsLayout::COLOR_CUPS ; ++i )
        EXPECT_DOUBLE_EQ( testLayout.positionOf( colors[ i ] ).steps , i * 200.0 / 6.0 ) << colors[ i ] ;
}

/* Inny tekst ( także inna wielkość liter ) trafia do kubka na nieznane kolory. */
TEST( CupsLayoutTest , OtherTextGoesToUnknownCup ){
    EXPECT_DOUBLE_EQ( testLayout.unknownPosition().steps , 500.0 / 3.0 ) ;
    for ( const auto color : { "blue" , "Brown " , "unknown" , "" , "re" , "redd" , "Red" , "0" } )
        EXPECT_EQ( testLayout.positionOf( color ) , testLayout.unknownPosition() ) << color ;
}

/* Kroki na obrót skalują pozycje ( np. mikrokroki 1/2 ). */
TEST( CupsLayoutTest , StepsPerRevolutionScales ){
    constexpr CupsLayout halfSteps {
        .stepsPerRevolution = 400 ,
        .cups = {{ { "red" , 0 } , { "orange" , 60 } , { "yellow" , 120 } , { "purple" , 180 } , { "green" , 240 } }} ,
        .unknownDegrees = 300 ,
    };
    EXPECT_DOUBLE_EQ( halfSteps.positionOf( "purple" ).steps , 200.0 ) ;
    EXPECT_DOUBLE_EQ( halfSteps.unknownPosition().steps , 1000.0 / 3.0 ) ;
}

/* Bazowanie kręci bez końca, kubek w pozycji 0 to zwykły ruch. */
TEST( CupsLayoutTest , SpinForeverIsInfinite ){
    EXPECT_TRUE( std::isinf( spinForever.steps ) ) ;
    EXPECT_FALSE( std::isinf( testLayout.positionOf( "red" ).steps ) ) ;
}

TEST_F( startSortingTest , HappyPath){
    testing::InSequence sq ;
    EXPECT_CALL( taskMockImpl ,   start() ).Times(1);

    sorter->startSorting() ;
}


/* Homing wyłącza czujnik dysków - przed każdym cukierkiem listenIT() włącza go ponownie ( gdy
 * już działa, nic nie zmienia ). Oba przebiegi w jednym teście, bo homing wykonuje się tylko raz na cały
 * program - ten test musi być pierwszym, który uruchamia zadanie. */
TEST_F( startSortingTest , disksSensorListensAgainAfterHoming ){
    setCalibration( 10 , 10 );
    testing::InSequence sq ;

    /* 1. przebieg: homing, ponowne włączenie czujnika, jeden cukierek */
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

    /* 2. przebieg: bez homingu; przy drugim cukierku czujnik nie daje się włączyć - sortowanie
     * się kończy */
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

/* Błędy kamery w pętli sortowania: UART sam ponawia i przeinstalowuje sterownik, Sorter widzi
 * tylko, że się poddał ( transferFailedBit ). Homing już był ( poprzedni test ). */
using CameraFailuresTest = SorterTesting ;

/* UART się poddał - sortowanie kończy się przed cukierkiem, nic nie jest sortowane. */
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

/* Kamera działa - cukierek trafia do swojego kubka. */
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

/* Sekwencja startowa po homingu: pomiar obrotów dysków na modelu podajnika. */
class DisksCalibrationTest : public SorterTesting {
protected:
    /* Dyski z 10 otworami i komora. Cukierek wpada w kroku `appearsAt` każdej podziałki ( 20 kroków ),
     * a wypada `flushTurn` kroków dalej. Dolny otwór zamyka się dopiero `closesAfter` kroków po
     * wpadnięciu: jeśli dyski staną wcześniej, cukierek przelatuje na wylot i nikt go nie widzi. */
    struct Feeder {
        long position { 0 };
        long appearsAt { 7 };
        long flushTurn { 10 };
        long closesAfter { 2 };
        size_t next { 0 };
        std::vector< std::string > candies;     /* kolory kolejnych cukierków, potem lejek jest pusty */
        std::string chamber;                    /* pusty napis - pusta komora */
        double cup { -1 };                      /* gdzie stoi karuzela */
        std::vector< std::pair< std::string , double > > dropped;   /* kolor i kubek */
        size_t fellThrough { 0 };

        void turn( const long steps ) {
            for ( long i { 0 } ; i < steps ; ++i ) {
                ++position;
                const long inPitch = ( ( position - appearsAt ) % 20 + 20 ) % 20;
                if ( inPitch == 0 && next < candies.size() ) chamber = candies[ next++ ];
                if ( inPitch == flushTurn && !chamber.empty() ) { dropped.emplace_back( chamber , cup ); chamber.clear(); }
            }
            const long stoppedAt = ( ( position - appearsAt ) % 20 + 20 ) % 20;
            const bool stuck { flushTurn > 20 };
            if ( stoppedAt < closesAfter && !stuck && !chamber.empty() ) { ++fellThrough; chamber.clear(); }
        }
        /* Kamera nie zna fioletowego - wysyła "unknown", tak samo jak dla pustej komory. */
        std::string seen() const { return chamber.empty() || chamber == "purple" ? "unknown" : chamber; }
    } feeder;

    int silentAfter { -1 };     /* po tylu wiadomościach kamera milknie, -1 - nigdy */
    int stopAfter { -1 };       /* po tylu pytaniach zadanie ma się zatrzymać ( zgłasza to raz, jak Mission ), -1 - nigdy */
    double totalTurn { 0 };
    int moves { 0 };            /* ruchy dysków */
    int movesAtStop { -1 };     /* ruchy do chwili zgłoszenia zatrzymania, -1 - nie było */

    void SetUp() override {
        EXPECT_CALL( staticMethodsTaskMOCK , waitMS( _ ) ).Times( testing::AnyNumber() );
        EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) ).Times( testing::AnyNumber() )
            .WillRepeatedly( [ this ]( const moveBlock_t &move , const moveInfo_t , const int ) { ++moves ; totalTurn += move.steps ; feeder.turn( std::lround( move.steps ) ); } );
        EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) ).Times( testing::AnyNumber() )
            .WillRepeatedly( [ this ]( const moveBlock_t &move , const moveInfo_t , const int ) { feeder.cup = move.steps; } );
        EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( _ , _ ) ).Times( testing::AnyNumber() )
            .WillRepeatedly( [ this ]( const uint32_t bits , const uint32_t delay ) {
                if ( bits == SignallingSensorMOCK::transferFailedBit ) return false;
                if ( delay == 0 ) return true;
                if ( totalTurn > 5000 ) return false;       /* błąd w kodzie nie może zawiesić testów */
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

    sorterErrFlags calibrate() { return sorter->calibrateDisks( execution() ); }
};

/* Z każdego położenia początkowego dysków i dla otworów trochę dalej lub bliżej: po kalibracji
 * cukierek leży w komorze, żaden następny nie przelatuje na wylot i nie trafia do złego kubka. */
TEST_F( DisksCalibrationTest , worksFromEveryStartAngle ){
    for ( const long flushTurn : { 10 , 11 , 12 } ) for ( long start { 0 } ; start < 20 ; ++start ) {
        SCOPED_TRACE( "start " + std::to_string( start ) + " , flushTurn " + std::to_string( flushTurn ) );
        feeder = {};
        const char *colors[] { "red" , "green" , "yellow" , "orange" };
        for ( int i { 0 } ; i < 60 ; ++i ) feeder.candies.push_back( colors[ i % 4 ] );
        feeder.flushTurn = flushTurn;
        feeder.position = start;
        totalTurn = 0;
        setCalibration( 0 , 0 );

        ASSERT_EQ( calibrate() , ErrCode::OK );
        const auto &measured = sorter->disksCalibration();
        ASSERT_TRUE( measured );
        EXPECT_NEAR( measured->measuredFlush , 8 , 3 );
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

/* Cukierek zostawiony w komorze trafia przed pomiarem do swojego kubka, te z pomiaru też. */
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

/* Po szybkim obrocie leży fioletowy, którego kamera nie zna: komora wygląda na pustą, więc pomiar się
 * powtarza z następnymi cukierkami. */
TEST_F( DisksCalibrationTest , unseenCandyRepeatsTheMeasurement ){
    feeder.candies = { "red" , "purple" , "green" , "yellow" , "orange" };
    feeder.position = 3;    /* pierwszy szybki obrót od razu łapie cukierka */

    ASSERT_EQ( calibrate() , ErrCode::OK );
    ASSERT_TRUE( sorter->disksCalibration() );
    ASSERT_GE( feeder.dropped.size() , 3u );
    EXPECT_EQ( feeder.dropped[ 1 ].first , "purple" );
    EXPECT_EQ( feeder.chamber , "yellow" );
}

/* Co drugi jest niewidoczny - po żadnej próbie nie widać następnego cukierka. */
TEST_F( DisksCalibrationTest , neverOnePitchFails ){
    for ( int i { 0 } ; i < 20 ; ++i ) { feeder.candies.push_back( "red" ); feeder.candies.push_back( "purple" ); }

    EXPECT_EQ( calibrate() , ErrCode::calibration );
    EXPECT_FALSE( sorter->disksCalibration() );
}

/* Zaklinowany cukierek: dyski nie kręcą się bez końca. */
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

/* Pusty lejek: dyski kręcą się, aż ktoś zatrzyma zadanie - to nie jest błąd. */
TEST_F( DisksCalibrationTest , emptyFunnelWaitsUntilStopped ){
    stopAfter = 300;

    EXPECT_EQ( calibrate() , ErrCode::OK );
    EXPECT_FALSE( sorter->disksCalibration() );
    EXPECT_EQ( moves , 300 );
    EXPECT_EQ( movesAtStop , 300 );
}

/* Prośba o zatrzymanie przychodzi raz i w dowolnej chwili - po niej dyski już się nie ruszają. */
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
        else { EXPECT_GE( stopAfter , 0 ) << after; break; }    /* skończyła wcześniej - prośby jeszcze nie było */
    }
    EXPECT_TRUE( sorter->disksCalibration() );
}

/* Całe zadanie po homingu ( był w poprzednich testach ): kalibracja, a potem każdy cukierek trafia
 * do swojego kubka i dyski się nie rozjeżdżają z otworami. */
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
    /* każdy cukierek z lejka jest policzony, najwyżej dwa przeleciały przy szukaniu pierwszego */
    EXPECT_EQ( feeder.dropped.size() + feeder.fellThrough , feeder.next );
    EXPECT_LE( feeder.fellThrough , 2u );
}

/* Silnik, który nie wystartuje, przerywa homing. */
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






