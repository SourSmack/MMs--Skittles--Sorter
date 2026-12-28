#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "mocks.hpp"
#include "ScurvePlanner.hpp"
#include "MoveBlock.hpp"
#include <cmath>
#include <limits>
#include <vector>

using ::testing::Return;
using ::testing::_;
using ::testing::AtLeast;
using ::testing::Mock;

using Planner = ScurvePlanner<moveBlock_t, TaskMOCK>;

/*-----------------------------------------------------------*/

/* Main fixtures */

class ScurveTesting : public ::testing::Test {
protected:
    Planner planner{};

    /* Runs the task body through the planner's own task - also verifies the binding. */
    void runTask() {
        planner.task.runEntry();
    }

    /* Mock execution the task function gets (planner.task is private - the fixture is a friend). */
    TaskMOCK::Execution &execution() { return planner.task.execution; }

    void TearDown() override {
        Mock::VerifyAndClearExpectations(&taskMockImpl);
        Mock::VerifyAndClearExpectations(&staticMethodsTaskMOCK);
    }
};

/*-----------------------------------------------------------*/

/* TESTS: start() */
using StartTest = ScurveTesting;

TEST_F(StartTest, failsWhenTaskIsAlreadyRunning) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(true));

    EXPECT_FALSE(planner.start());
}

/* Returns at `if ( !taskHandle.start() )` */
TEST_F(StartTest, failsWhenTaskStartFails) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(false));

    EXPECT_CALL(taskMockImpl, start())
        .WillOnce(Return(false));

    EXPECT_FALSE(planner.start());
}

/* Passes all conditions (success) */
TEST_F(StartTest, succeedsWhenTaskStartsSuccessfully) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(false));

    EXPECT_CALL(taskMockImpl, start())
        .WillOnce(Return(true));

    EXPECT_TRUE(planner.start());
}

/*-----------------------------------------------------------*/

/* TESTS: stop() */
using StopTest = ScurveTesting;

/* Returns at `if ( !taskHandle.isRunning() )` */
TEST_F(StopTest, succeedsImmediatelyIfNotRunning) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(false));

    EXPECT_TRUE(planner.stop());
}

/* Returns at `if ( !taskHandle.join() )` */
TEST_F(StopTest, failsIfTaskJoinFails) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(true));

    EXPECT_CALL(taskMockImpl, join())
        .WillOnce(Return(false));

    EXPECT_FALSE(planner.stop());
}

/* Passes all conditions (success) */
TEST_F(StopTest, succeedsIfTaskJoinSucceeds) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(true));

    EXPECT_CALL(taskMockImpl, join())
        .WillOnce(Return(true));

    EXPECT_TRUE(planner.stop());
}

/*-----------------------------------------------------------*/

/* TESTS: pause() / resume() */
using ControlBitsTest = ScurveTesting;

/* The pause/resume bits of the default parent -> child layout (fromMissionEvent). */
static uint32_t pauseBits()  { return fromMissionEvent::pauseMission.bits; }
static uint32_t resumeBits() { return fromMissionEvent::resumeMission.bits; }

TEST_F(ControlBitsTest, pauseFailsIfNotifyFails) {
    EXPECT_CALL(taskMockImpl, notifyExecution(pauseBits())).WillOnce(Return(false));
    EXPECT_FALSE(planner.pause());
}

TEST_F(ControlBitsTest, pauseSucceedsIfNotifySucceeds) {
    EXPECT_CALL(taskMockImpl, notifyExecution(pauseBits())).WillOnce(Return(true));
    EXPECT_TRUE(planner.pause());
}

TEST_F(ControlBitsTest, resumeFailsIfNotifyFails) {
    EXPECT_CALL(taskMockImpl, notifyExecution(resumeBits())).WillOnce(Return(false));
    EXPECT_FALSE(planner.resume());
}

TEST_F(ControlBitsTest, resumeSucceedsIfNotifySucceeds) {
    EXPECT_CALL(taskMockImpl, notifyExecution(resumeBits())).WillOnce(Return(true));
    EXPECT_TRUE(planner.resume());
}

/*-----------------------------------------------------------*/

/* TESTS: enqueue() and the limit MAXBUFFOR */
using EnqueueTest = ScurveTesting;

/* Basic test: a move is accepted */
TEST_F(EnqueueTest, successfullyQueuesMotion) {
    moveBlock_t motion{};
    EXPECT_TRUE(planner.enqueue(motion));
}

/* The buffer is filled step by step */
TEST_F(EnqueueTest, fillsBufferAndRejectsExcess) {
    moveBlock_t motion{};

    /* Filled up to the limit (MAXBUFFOR = 64) */
    for (int i = 0; i < 64; ++i) {
        EXPECT_TRUE(planner.enqueue(motion)) << "Should add the element at index " << i;
    }

    /* The buffer is full: the first condition of enqueue(), if(movesQ.full()) */
    EXPECT_FALSE(planner.enqueue(motion)) << "Element 65 should be rejected";
}

/*-----------------------------------------------------------*/

/* TESTS: the loop of the task ( with staticMethodsTaskMOCK ) */
using TaskLoopTest = ScurveTesting;

/* The task function ends when `stopRequested()` returns true */
TEST_F(TaskLoopTest, taskExitsOnStopRequest) {
    auto& execution = this->execution();
    /* The loop checks stopRequested() first and ends at once on true. */
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(true));
    EXPECT_CALL(execution, waitForMissionEvents(_, _)).Times(0);

    runTask();
}

/* One iteration with an empty queue: no pause -> a wait ( no busy loop ) -> stop. */
TEST_F(TaskLoopTest, emptyQueueWaitsUntilStop) {
    auto& execution = this->execution();
    testing::InSequence seq;
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(false));
    EXPECT_CALL(execution, waitForMissionEvents(_, _)).WillOnce(Return(false));
    EXPECT_CALL(execution, waitMS(_));
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(true));

    runTask();
}

/* A paused task sleeps until resume(), an event other than resume doesn't wake it for good. */
TEST_F(TaskLoopTest, pausedTaskWaitsForResume) {
    auto& execution = this->execution();
    testing::InSequence seq;
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(false));
    EXPECT_CALL(execution, waitForMissionEvents(fromMissionEvent::pauseMission, 0)).WillOnce(Return(true));
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(false));
    EXPECT_CALL(execution, waitForMissionEvents(fromMissionEvent::resumeMission, TaskMOCK::MAX_DELAY)).WillOnce(Return(false));
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(false));
    EXPECT_CALL(execution, waitForMissionEvents(fromMissionEvent::resumeMission, TaskMOCK::MAX_DELAY)).WillOnce(Return(true));
    EXPECT_CALL(execution, waitMS(_));                                  /* works again: the empty queue */
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(true));

    runTask();
}

/* stop() ends a paused task without resume(). */
TEST_F(TaskLoopTest, pausedTaskCanBeStopped) {
    auto& execution = this->execution();
    testing::InSequence seq;
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(false));
    EXPECT_CALL(execution, waitForMissionEvents(fromMissionEvent::pauseMission, 0)).WillOnce(Return(true));
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(false));
    EXPECT_CALL(execution, waitForMissionEvents(fromMissionEvent::resumeMission, _)).WillOnce(Return(false));
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(true));
    EXPECT_CALL(execution, waitMS(_)).Times(0);

    runTask();
}

/* A queued move: the task calculates the motions, recieve() returns them in order and an empty one at the end. */
TEST_F(TaskLoopTest, queuedMoveComesOutOfRecieve) {
    auto& execution = this->execution();
    ASSERT_TRUE(planner.enqueue(moveBlock_t{ 10 }));

    /* The receiver ( like Nema's task ) takes motions while the task waits for space in the queue. */
    uint32_t steps = 0;
    auto drain = [&] { while (auto motion = planner.recieve()) steps += motion.steps; };

    /* The first iteration takes the move, the next ones calculate the slices ( with a large margin ), then stop. */
    int turns = 0;
    EXPECT_CALL(execution, stopRequested()).WillRepeatedly(testing::Invoke([&] { return ++turns > 500; }));
    EXPECT_CALL(execution, waitForMissionEvents(_, _)).WillRepeatedly(Return(false));
    EXPECT_CALL(execution, waitMS(_)).WillRepeatedly(testing::InvokeWithoutArgs(drain));

    runTask();
    drain();

    EXPECT_EQ(steps, 10u);
    EXPECT_FALSE(planner.recieve()) << "Empty queue -> empty motion";
}

/*-----------------------------------------------------------*/

/* TESTS: calculateFrequency() - motions for the queue of FastAccelStepper */
using MotionTest = ScurveTesting;

/* Collects all motions of one move, up to a limit. */
static std::vector<motionBlock_t> motionsOf(Planner &planner, const moveBlock_t &move, size_t limit = 100000) {
    std::vector<motionBlock_t> motions;
    while (motions.size() < limit) {
        auto motion = planner.calculateFrequency(move);
        if (!motion) break;
        motions.push_back(motion);
    }
    return motions;
}

/* The sum of the steps equals the length of the move, also after rounding ( 33.33 steps = 60° ). */
TEST_F(MotionTest, stepsSumUpToTheMove) {
    for (const double length : { 33.0, 167.0, 200.0 / 6.0 , 1.0 }) {
        uint32_t steps = 0;
        for (const auto &motion : motionsOf(planner, moveBlock_t{ length })) {
            steps += motion.steps;
            EXPECT_FALSE(motion.dir);
        }
        EXPECT_EQ(steps, static_cast<uint32_t>(std::lround(length))) << "Move " << length;
    }
}

/* Every motion meets the limits of FastAccelStepper's queue ( 16-bit ticks, 8-bit steps, >= 200 us ). */
TEST_F(MotionTest, motionsMeetQueueLimits) {
    const auto motions = motionsOf(planner, moveBlock_t{ 5000, 0, 20000, 30000, 0, 20000 });
    ASSERT_FALSE(motions.empty());
    for (const auto &motion : motions) {
        EXPECT_LE(motion.ticks, 65535u);
        EXPECT_LE(motion.steps, 255u);
        EXPECT_GE(motion.steps == 0 ? motion.ticks : motion.ticks * motion.steps, 3200u);
    }
}

/* A negative move: backwards, the same number of steps. */
TEST_F(MotionTest, negativeMoveGoesBackwards) {
    uint32_t steps = 0;
    for (const auto &motion : motionsOf(planner, moveBlock_t{ -67 })) {
        steps += motion.steps;
        EXPECT_TRUE(motion.dir);
    }
    EXPECT_EQ(steps, 67u);
}

/* A move of 0 steps ( e.g. to the current cup ) ends at once. */
TEST_F(MotionTest, zeroMoveEndsAtOnce) {
    EXPECT_FALSE(planner.calculateFrequency(moveBlock_t{ 0 }));
}

/* An infinite move ( homing ) doesn't end: it speeds up and keeps making steps. */
TEST_F(MotionTest, infiniteMoveKeepsGoing) {
    const moveBlock_t spin{ std::numeric_limits<double>::infinity() };
    uint32_t steps = 0;
    for (int i = 0; i < 1000; ++i) {
        auto motion = planner.calculateFrequency(spin);
        ASSERT_TRUE(motion) << "Ended after " << i << " motions";
        steps += motion.steps;
    }
    /* 1000 x 4 ms = 4 s: ~200 steps / s after speeding up. */
    EXPECT_GT(steps, 400u);
}

/* The speed stays within the given one: no slice has more steps than 200 / s * 4 ms + 1. */
TEST_F(MotionTest, speedStaysAtTraversalSpeed) {
    for (const auto &motion : motionsOf(planner, moveBlock_t{ 1000 })) {
        EXPECT_LE(motion.steps, 2u);
    }
}

/* stop() drops the move in progress, the next one starts from the beginning. */
TEST_F(MotionTest, stopDropsTheMoveInProgress) {
    EXPECT_CALL(taskMockImpl, isRunning()).WillOnce(Return(false));
    for (int i = 0; i < 50; ++i) planner.calculateFrequency(moveBlock_t{ 100 });
    planner.stop();

    uint32_t steps = 0;
    for (const auto &motion : motionsOf(planner, moveBlock_t{ 33 })) steps += motion.steps;
    EXPECT_EQ(steps, 33u);
}
