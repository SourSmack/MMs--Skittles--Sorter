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

    /* Nema's task is private: the fixture is a friend, the tests ( derived classes ) are not. */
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

    /* calculateFrequency and enqueue alternate until an empty block. */
    for (int i = 0; i < 4; ++i) {
        EXPECT_CALL(plannerMockImpl, calculateFrequency(_)).WillOnce(Return(VALID_BLOCK));
        EXPECT_CALL(stepperMockImpl, enqueue(VALID_BLOCK));
    }
    EXPECT_CALL(plannerMockImpl, calculateFrequency(_)).WillOnce(Return(INVALID_BLOCK));
    EXPECT_CALL(plannerMockImpl, start()).Times(1);

    nemaEngine.moveToCup(moveBlock_t{ 0 }, moveInfo_t{ false, false }, 0);
}

/*-----------------------------------------------------------*/

/* Position of the engine: move() is relative, moveTo() / moveToCup() are absolute. */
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

    /* A move for which the planner returns `block` `count` times, then the end. */
    void expectMotions( const double steps , const motionBlock_t block , const int count ) {
        testing::Sequence seq;
        for (int i = 0; i < count; ++i)
            EXPECT_CALL(plannerMockImpl, calculateFrequency(Field(&moveBlock_t::steps, steps))).InSequence(seq).WillOnce(Return(block));
        EXPECT_CALL(plannerMockImpl, calculateFrequency(Field(&moveBlock_t::steps, steps))).InSequence(seq).WillOnce(Return(INVALID_BLOCK));
    }
};

/* The position counts the steps passed to the motor, with their direction. */
TEST_F(PositionTesting, countsStepsWithDirection) {
    expectMotions( -8 , VALID_BLOCK , 4 );          /* 4 x 2 steps backwards */
    nemaEngine.move( moveBlock_t{ -8 } );
    EXPECT_EQ( nemaEngine.position() , -8 );

    expectMotions( 5 , motionBlock_t{ 100, 5, false } , 1 );
    nemaEngine.move( moveBlock_t{ 5 } );
    EXPECT_EQ( nemaEngine.position() , -3 );
}

/* moveToCup() goes to a position: the planner gets the difference to the current one. */
TEST_F(PositionTesting, moveToCupIsAbsolute) {
    expectMotions( 33 , motionBlock_t{ 100, 33, false } , 1 );
    nemaEngine.moveToCup( moveBlock_t{ 33 } );
    EXPECT_EQ( nemaEngine.position() , 33 );

    /* From 33 to 100: 67 steps forward. */
    expectMotions( 67 , motionBlock_t{ 100, 67, false } , 1 );
    nemaEngine.moveToCup( moveBlock_t{ 100 } );
    EXPECT_EQ( nemaEngine.position() , 100 );

    /* Back to 0 ( red cup ): 100 steps backwards. */
    expectMotions( -100 , motionBlock_t{ 100, 100, true } , 1 );
    nemaEngine.moveToCup( moveBlock_t{ 0 } );
    EXPECT_EQ( nemaEngine.position() , 0 );
}

/* An infinite move goes through the planner's queue ( doesn't block ), stop() sets the position to 0. */
TEST_F(PositionTesting, infiniteMoveIsQueuedAndStopZeroes) {
    expectMotions( 20 , motionBlock_t{ 100, 20, false } , 1 );
    nemaEngine.move( moveBlock_t{ 20 } );

    EXPECT_CALL(plannerMockImpl, calculateFrequency(_)).Times(0);
    EXPECT_CALL(plannerMockImpl, enqueue(Field(&moveBlock_t::steps, std::numeric_limits<double>::infinity())));
    nemaEngine.move( moveBlock_t{ std::numeric_limits<double>::infinity() } );

    /* The task first ( it passes nothing more on ), then the motor and the planner. */
    testing::InSequence seq;
    EXPECT_CALL(taskMockImpl, join()).WillOnce(Return(true));
    EXPECT_CALL(stepperMockImpl, stop()).WillOnce(Return(true));
    EXPECT_CALL(plannerMockImpl, stop()).WillOnce(Return(true));
    nemaEngine.stop();

    EXPECT_EQ( nemaEngine.position() , 0 );
}

/* A stopped engine makes no moves. */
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

/* Nema's task passes the motions of the planner's queue to the motor, without busy waiting. */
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
