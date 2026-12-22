#include "ConceptsConfig.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "Nema.hpp"
#include "mocks.hpp"
#include <limits>

class NemaTesting : public ::testing::Test {
protected:
    PlannerMOCK planner;
    StepperMOCK stepper;
    Nema<PlannerMOCK, StepperMOCK, BasicTaskMOCK<NemaFromMissionEvent>> nemaEngine{ 0, 0, planner, stepper };
    const motionBlock_t VALID_BLOCK { 1, 2, true };
    const motionBlock_t INVALID_BLOCK { 0, 0, false };

    /* Zadanie Nema jest prywatne - fixture jest przyjacielem, testy ( klasy pochodne ) już nie. */
    auto &relayExecution() { return nemaEngine.task.execution; }
    void runRelay() { nemaEngine.task.runEntry(); }

    void TearDown() override {
        testing::Mock::VerifyAndClearExpectations(&plannerMockImpl);
        testing::Mock::VerifyAndClearExpectations(&stepperMockImpl);
        testing::Mock::VerifyAndClearExpectations(&taskMockImpl);
    }
};

using start = NemaTesting;
using moveToCup = NemaTesting;

using ::testing::_;
using ::testing::Return;

TEST_F(start, HappyPath) {
    testing::InSequence seq;

    EXPECT_CALL(stepperMockImpl, start()).Times(1).WillOnce(Return(true));
    EXPECT_CALL(plannerMockImpl, start()).Times(1).WillOnce(Return(true));
    EXPECT_CALL(taskMockImpl, start()).Times(1).WillOnce(Return(true));

    auto result = nemaEngine.start();

    EXPECT_EQ(result, true);
}

TEST_F(moveToCup, HappyPathEnqueue) {
    EXPECT_CALL(stepperMockImpl, start()).WillOnce(Return(true));
    EXPECT_CALL(plannerMockImpl, start()).WillOnce(Return(true));
    EXPECT_CALL(taskMockImpl, start()).WillOnce(Return(true));

    nemaEngine.start();
    testing::InSequence seq;

    EXPECT_CALL(plannerMockImpl, enqueue(_)).Times(1);

    nemaEngine.moveToCup(moveBlock_t{ 0 }, moveInfo_t{ true, true }, 0);
}

TEST_F(moveToCup, HappyPathNotEnqueue) {
    EXPECT_CALL(stepperMockImpl, start()).WillOnce(Return(true));
    EXPECT_CALL(plannerMockImpl, start()).WillOnce(Return(true));
    EXPECT_CALL(taskMockImpl, start()).WillOnce(Return(true));

    nemaEngine.start();

    testing::InSequence seq;

    EXPECT_CALL(plannerMockImpl, stop()).Times(1);

    /* Kod wykonuje na przemian: calculateFrequency -> enqueue, aż do niepoprawnego bloku. */
    for (int i = 0; i < 4; ++i) {
        EXPECT_CALL(plannerMockImpl, calculateFrequency(_)).WillOnce(Return(VALID_BLOCK));
        EXPECT_CALL(stepperMockImpl, enqueue(VALID_BLOCK));
    }
    EXPECT_CALL(plannerMockImpl, calculateFrequency(_)).WillOnce(Return(INVALID_BLOCK));
    EXPECT_CALL(plannerMockImpl, start()).Times(1);

    nemaEngine.moveToCup(moveBlock_t{ 0 }, moveInfo_t{ false, false }, 0);
}

/*-----------------------------------------------------------*/

/* Pozycja silnika: move() względny, moveTo() / moveToCup() bezwzględny. */
using ::testing::Field;
using ::testing::AnyNumber;

class PositionTesting : public NemaTesting {
protected:
    void SetUp() override {
        ON_CALL(stepperMockImpl, start()).WillByDefault(Return(true));
        ON_CALL(plannerMockImpl, start()).WillByDefault(Return(true));
        ON_CALL(plannerMockImpl, stop()).WillByDefault(Return(true));
        ON_CALL(taskMockImpl, start()).WillByDefault(Return(true));
        EXPECT_CALL(stepperMockImpl, start()).Times(AnyNumber());
        EXPECT_CALL(plannerMockImpl, start()).Times(AnyNumber());
        EXPECT_CALL(plannerMockImpl, stop()).Times(AnyNumber());
        EXPECT_CALL(taskMockImpl, start()).Times(AnyNumber());
        EXPECT_CALL(stepperMockImpl, enqueue(_)).Times(AnyNumber());
        nemaEngine.start();
    }

    /* Ruch, po którym planner oddaje `count` razy `block`, a potem koniec. */
    void expectMotions( const double steps , const motionBlock_t block , const int count ) {
        testing::Sequence seq;
        for (int i = 0; i < count; ++i)
            EXPECT_CALL(plannerMockImpl, calculateFrequency(Field(&moveBlock_t::steps, steps))).InSequence(seq).WillOnce(Return(block));
        EXPECT_CALL(plannerMockImpl, calculateFrequency(Field(&moveBlock_t::steps, steps))).InSequence(seq).WillOnce(Return(INVALID_BLOCK));
    }
};

/* Pozycja liczy kroki przekazane do silnika, z kierunkiem. */
TEST_F(PositionTesting, countsStepsWithDirection) {
    expectMotions( -8 , VALID_BLOCK , 4 );          /* 4 x 2 kroki wstecz */
    nemaEngine.move( moveBlock_t{ -8 } );
    EXPECT_EQ( nemaEngine.position() , -8 );

    expectMotions( 5 , motionBlock_t{ 100, 5, false } , 1 );
    nemaEngine.move( moveBlock_t{ 5 } );
    EXPECT_EQ( nemaEngine.position() , -3 );
}

/* moveToCup() jedzie do pozycji: planner dostaje różnicę względem obecnej pozycji. */
TEST_F(PositionTesting, moveToCupIsAbsolute) {
    expectMotions( 33 , motionBlock_t{ 100, 33, false } , 1 );
    nemaEngine.moveToCup( moveBlock_t{ 33 } );
    EXPECT_EQ( nemaEngine.position() , 33 );

    /* Z 33 do 100: 67 kroków naprzód. */
    expectMotions( 67 , motionBlock_t{ 100, 67, false } , 1 );
    nemaEngine.moveToCup( moveBlock_t{ 100 } );
    EXPECT_EQ( nemaEngine.position() , 100 );

    /* Z powrotem do 0 ( czerwony kubek ): 100 kroków wstecz. */
    expectMotions( -100 , motionBlock_t{ 100, 100, true } , 1 );
    nemaEngine.moveToCup( moveBlock_t{ 0 } );
    EXPECT_EQ( nemaEngine.position() , 0 );
}

/* Nieskończony ruch idzie przez kolejkę plannera ( nie blokuje ), a stop() ustawia pozycję 0. */
TEST_F(PositionTesting, infiniteMoveIsQueuedAndStopZeroes) {
    expectMotions( 20 , motionBlock_t{ 100, 20, false } , 1 );
    nemaEngine.move( moveBlock_t{ 20 } );

    EXPECT_CALL(plannerMockImpl, calculateFrequency(_)).Times(0);
    EXPECT_CALL(plannerMockImpl, enqueue(Field(&moveBlock_t::steps, std::numeric_limits<double>::infinity())));
    nemaEngine.move( moveBlock_t{ std::numeric_limits<double>::infinity() } );

    /* Najpierw zadanie ( nic już nie przekaże ), potem silnik i planner. */
    testing::InSequence seq;
    EXPECT_CALL(taskMockImpl, join()).WillOnce(Return(true));
    EXPECT_CALL(stepperMockImpl, stop()).WillOnce(Return(true));
    EXPECT_CALL(plannerMockImpl, stop()).WillOnce(Return(true));
    nemaEngine.stop();

    EXPECT_EQ( nemaEngine.position() , 0 );
}

/* Zatrzymany silnik nie wykonuje ruchów. */
TEST_F(PositionTesting, stoppedEngineIgnoresMoves) {
    EXPECT_CALL(taskMockImpl, join()).WillOnce(Return(true));
    EXPECT_CALL(stepperMockImpl, stop()).WillOnce(Return(true));
    nemaEngine.stop();

    EXPECT_CALL(plannerMockImpl, calculateFrequency(_)).Times(0);
    EXPECT_CALL(plannerMockImpl, enqueue(_)).Times(0);
    nemaEngine.moveToCup( moveBlock_t{ 50 } );
    EXPECT_EQ( nemaEngine.position() , 0 );
}

/*-----------------------------------------------------------*/

/* Zadanie Nema: przekazuje ruchy z kolejki plannera do silnika, bez kręcenia się w miejscu. */
using relayTask = NemaTesting;

TEST_F(relayTask, passesMotionsAndWaitsWhenEmpty) {
    auto &execution = relayExecution();
    testing::InSequence seq;

    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(false));
    EXPECT_CALL(plannerMockImpl, recieve()).WillOnce(Return(VALID_BLOCK));
    EXPECT_CALL(stepperMockImpl, enqueue(VALID_BLOCK));

    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(false));
    EXPECT_CALL(plannerMockImpl, recieve()).WillOnce(Return(INVALID_BLOCK));
    EXPECT_CALL(execution, waitMS(_));

    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(true));

    runRelay();
}
