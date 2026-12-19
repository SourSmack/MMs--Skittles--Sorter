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

    SorterTesting() {
        /* Konstrukcja głównego obiektu Sortera w miejscu */
        sorter.emplace( eventFlags, slideEng, slideSensor, disksEng, disksSensor );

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

    EXPECT_CALL( engMockImpl , moveToCupImpl( cupsMoves[ 0 ] , testing::_, testing::_)).Times(1) ;

    EXPECT_CALL( engMockImpl , moveImpl( testing::_ , testing::_, testing::_)).Times(1) ;

    auto result = sorter->sortSingleCandy() ; 

    EXPECT_EQ( result , ErrCode::OK ) ;



}

/* Empty message - the camera hasn't sent anything yet. */
TEST_F( sortSingleCandyTEST , EmptyMessageGoesToUnknownCup ){
    EXPECT_CALL( engMockImpl , moveImpl( testing::_ , testing::_, testing::_)).Times(2);
    EXPECT_CALL( disksSensor , getSample() ).Times(1).WillOnce( testing::Return( SignallingSensorMOCK::message_t{} ) );
    EXPECT_CALL( engMockImpl , moveToCupImpl( cupsMoves[ UNKNOWN_CUP_IDX ] , testing::_, testing::_)).Times(1) ;

    EXPECT_EQ( sorter->sortSingleCandy() , ErrCode::OK ) ;
}

/* Wybór kubka po kolorze ( indeks w cupsMoves ). */
TEST( CupIdxOfTest , EveryColorHasItsOwnCup ){
    EXPECT_EQ( cupIdxOf( "red" )    , 0u ) ;
    EXPECT_EQ( cupIdxOf( "orange" ) , 1u ) ;
    EXPECT_EQ( cupIdxOf( "yellow" ) , 2u ) ;
    EXPECT_EQ( cupIdxOf( "purple" ) , 3u ) ;
    EXPECT_EQ( cupIdxOf( "green" )  , 4u ) ;
}

/* Kubki co 60°: pozycje w krokach silnika ( 200 kroków / obrót ), czerwony w pozycji 0. */
TEST( CupsMovesTest , CupsAre60DegreesApart ){
    for ( size_t i { 0 } ; i < cupsMoves.size() ; ++i )
        EXPECT_DOUBLE_EQ( cupsMoves[ i ].steps , i * 200.0 / 6.0 ) << "kubek " << i ;
}

/* Bazowanie kręci bez końca, ruch o 0 kroków to czerwony kubek. */
TEST( CupsMovesTest , SpinForeverIsInfinite ){
    EXPECT_TRUE( std::isinf( spinForever.steps ) ) ;
    EXPECT_FALSE( std::isinf( cupsMoves[ 0 ].steps ) ) ;
}

TEST( CupIdxOfTest , OtherTextGoesToUnknownCup ){
    for ( const auto color : { "blue" , "Brown " , "unknown" , "" , "re" , "redd" , "Red" , "0" } )
        EXPECT_EQ( cupIdxOf( color ) , UNKNOWN_CUP_IDX ) << color ;
}

TEST_F( startSortingTest , HappyPath){
    testing::InSequence sq ;
    EXPECT_CALL( taskMockImpl ,   start() ).Times(1);

    sorter->startSorting() ;
}


/* Homing wyłącza czujnik dysków - przed sortowaniem musi zostać włączony ponownie ( status() ->
 * stopped -> listenIT() ). Oba przebiegi w jednym teście, bo homing wykonuje się tylko raz na cały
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
    EXPECT_CALL( disksSensor , status() ).WillOnce( Return( SensorStatus::stopped ) );
    EXPECT_CALL( disksSensor , listenIT() ).WillOnce( Return( true ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( disksSensor , getSample() ).WillOnce( Return( SignallingSensorMOCK::messageOf( "green\n" ) ) );
    EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( true ) );

    /* 2. przebieg: bez homingu, czujnik już odbiera; przy drugim cukierku jest zatrzymany i nie
     * daje się włączyć - sortowanie się kończy */
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( false ) );
    EXPECT_CALL( disksSensor , status() ).WillOnce( Return( SensorStatus::listening ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( disksSensor , getSample() ).WillOnce( Return( SignallingSensorMOCK::messageOf( "red\n" ) ) );
    EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) );
    EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( false ) );
    EXPECT_CALL( disksSensor , status() ).WillOnce( Return( SensorStatus::stopped ) );
    EXPECT_CALL( disksSensor , listenIT() ).WillOnce( Return( false ) );

    runTask() ;
    EXPECT_EQ( sorter->getStatus() , ErrCode::OK ) ;

    runTask() ;
    EXPECT_EQ( sorter->getStatus() , ErrCode::disksSensor ) ;
}

/* Błędy kamery w pętli sortowania. Homing już był ( poprzedni test ), więc zadanie od razu sortuje. */
class CameraFailuresTest : public SorterTesting {
protected:
    /* Jeden cukierek: sprawdzenie kamery ( `state` ) , ewentualne wznowienie i sortowanie. */
    void expectCandy( const SensorStatus state , const bool recovered = true ){
        EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( false ) );
        EXPECT_CALL( disksSensor , status() ).WillOnce( Return( state ) );
        if ( state == SensorStatus::failed )
            EXPECT_CALL( disksSensor , recover() ).WillOnce( Return( recovered ) );
        if ( !recovered ) return ;
        EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
        EXPECT_CALL( disksSensor , getSample() ).WillOnce( Return( SignallingSensorMOCK::messageOf( "red\n" ) ) );
        EXPECT_CALL( engMockImpl , moveToCupImpl( _ , _ , _ ) );
        EXPECT_CALL( engMockImpl , moveImpl( _ , _ , _ ) );
    }
};

/* Błąd transmisji: kamera jest wznawiana, a cukierek sortowany normalnie. */
TEST_F( CameraFailuresTest , failedCameraIsRecovered ){
    testing::InSequence sq ;
    expectCandy( SensorStatus::failed );
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( true ) );

    runTask() ;
    EXPECT_EQ( sorter->getStatus() , ErrCode::OK ) ;
}

/* Wznowienie się nie udało - sortowanie się kończy. */
TEST_F( CameraFailuresTest , failedRecoveryStopsSorting ){
    testing::InSequence sq ;
    expectCandy( SensorStatus::failed , false );

    runTask() ;
    EXPECT_EQ( sorter->getStatus() , ErrCode::disksSensor ) ;
}

/* 3 błędy pod rząd: łącze uznane za martwe, trzeci błąd nie jest już wznawiany. */
TEST_F( CameraFailuresTest , threeFailuresInARowStopSorting ){
    testing::InSequence sq ;
    expectCandy( SensorStatus::failed );
    expectCandy( SensorStatus::failed );
    EXPECT_CALL( execution() , stopRequested() ).WillOnce( Return( false ) );
    EXPECT_CALL( disksSensor , status() ).WillOnce( Return( SensorStatus::failed ) );
    EXPECT_CALL( disksSensor , recover() ).Times( 0 );

    runTask() ;
    EXPECT_EQ( sorter->getStatus() , ErrCode::disksSensor ) ;
}

/* Udany cukierek zeruje licznik: błędy nie pod rząd nie zatrzymują sortowania. */
TEST_F( CameraFailuresTest , goodCandyResetsFailureCount ){
    testing::InSequence sq ;
    expectCandy( SensorStatus::failed );
    expectCandy( SensorStatus::failed );
    expectCandy( SensorStatus::listening );
    expectCandy( SensorStatus::failed );
    expectCandy( SensorStatus::failed );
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






