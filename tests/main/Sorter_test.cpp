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

    SorterTesting() {
        /* Konstrukcja głównego obiektu Sortera w miejscu */
        sorter.emplace( eventFlags, slideEng, slideSensor, disksEng, disksSensor, layout );

        /* Silniki startują przed homingiem i po nim - poza kolejnością testów, chyba że test
         * sprawdza start() wprost. */
        ON_CALL( engMockImpl , start() ).WillByDefault( testing::Return( true ) );
        EXPECT_CALL( engMockImpl , start() ).Times( testing::AnyNumber() );
    }

    /* Uruchamia funkcję zadania tak, jak związał ją Sorter (zadanie jest prywatne - fixture to friend). */
    void runTask() { sorter->sortingTask.runEntry(); }
    TaskMOCK::Execution &execution() { return sorter->sortingTask.execution; }

    void TearDown() override {
        testing::Mock::VerifyAndClearExpectations(&engMockImpl);
        testing::Mock::VerifyAndClearExpectations(&taskMockImpl);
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
    testing::InSequence seq ;

    EXPECT_CALL( engMockImpl , moveImpl( testing::_ , testing::_, testing::_)).Times(1);

    EXPECT_CALL( disksSensor , getSample() ).Times(1).WillOnce( testing::Return( SignallingSensorMOCK::messageOf( "red\n" ) ) );

    EXPECT_CALL( engMockImpl , moveToCupImpl( layout.positionOf( "red" ) , testing::_, testing::_)).Times(1) ;

    EXPECT_CALL( engMockImpl , moveImpl( testing::_ , testing::_, testing::_)).Times(1) ;

    auto result = sorter->sortSingleCandy() ; 

    EXPECT_EQ( result , ErrCode::OK ) ;



}

/* Empty message - the camera hasn't sent anything yet. */
TEST_F( sortSingleCandyTEST , EmptyMessageGoesToUnknownCup ){
    EXPECT_CALL( engMockImpl , moveImpl( testing::_ , testing::_, testing::_)).Times(2);
    EXPECT_CALL( disksSensor , getSample() ).Times(1).WillOnce( testing::Return( SignallingSensorMOCK::message_t{} ) );
    EXPECT_CALL( engMockImpl , moveToCupImpl( layout.unknownPosition() , testing::_, testing::_)).Times(1) ;

    EXPECT_EQ( sorter->sortSingleCandy() , ErrCode::OK ) ;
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
    EXPECT_CALL( disksSensor , getSample() ).WillOnce( Return( SignallingSensorMOCK::messageOf( "green\n" ) ) );
    EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( true ) );

    /* 2. przebieg: bez homingu; przy drugim cukierku czujnik nie daje się włączyć - sortowanie
     * się kończy */
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( false ) );
    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( SignallingSensorMOCK::transferFailedBit , 0 ) ).WillOnce( Return( false ) );
    EXPECT_CALL( disksSensor , listenIT() ).WillOnce( Return( true ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( disksSensor , getSample() ).WillOnce( Return( SignallingSensorMOCK::messageOf( "red\n" ) ) );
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
    testing::InSequence sq ;
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( false ) );
    EXPECT_CALL( (eventGroupMockImpl<DummyGroup, DummyMember>) , waitBits( SignallingSensorMOCK::transferFailedBit , 0 ) ).WillOnce( Return( false ) );
    EXPECT_CALL( disksSensor , listenIT() ).WillOnce( Return( true ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( disksSensor , getSample() ).WillOnce( Return( SignallingSensorMOCK::messageOf( "yellow\n" ) ) );
    EXPECT_CALL( engMockImpl , moveToCupImpl( layout.positionOf( "yellow" ) , _ , _ ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( true ) );

    runTask() ;
    EXPECT_EQ( sorter->getStatus() , ErrCode::OK ) ;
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






