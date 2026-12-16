#include "ConceptsConfig.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "mocks.hpp"
#include "ScurvePlanner.hpp"
#include "moveStructures.hpp"

using ::testing::Return;
using ::testing::_;
using ::testing::AtLeast;
using ::testing::Mock;

using RESULT = Scurve::RESULT;

class EnqueueCallbackMock {
public:
    MOCK_METHOD(void, enqueue, (const RESULT& move));
};
static EnqueueCallbackMock* g_callbackMock = nullptr;

void testAdapter(const RESULT& move) {
    if (g_callbackMock) g_callbackMock->enqueue(move);
}

/*-----------------------------------------------------------*/

/* Fixture Główne */

class ScurveTesting : public ::testing::Test {
protected:
    ScurvePlanner<moveBlock_t, TaskMOCK> planner{ testAdapter };

    /* Runs the task body through the planner's own task - also verifies the binding. */
    void runTask() {
        planner.task.runEntry();
    }

    /* Mock execution the task function gets (planner.task is private - the fixture is a friend). */
    TaskMOCK::Execution &execution() { return planner.task.execution; }

    void SetUp() override {
        g_callbackMock = new EnqueueCallbackMock();
    }

    void TearDown() override {
        delete g_callbackMock;
        g_callbackMock = nullptr;

        Mock::VerifyAndClearExpectations(&taskMockImpl);
        Mock::VerifyAndClearExpectations(&staticMethodsTaskMOCK);
    }
};

/*-----------------------------------------------------------*/

/* TESTY: start() */
using StartTest = ScurveTesting;

TEST_F(StartTest, failsWhenTaskIsAlreadyRunning) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(true));

    EXPECT_FALSE(planner.start(testAdapter));
}

/* Krok 2: Wychodzi na `if ( !taskHandle.start() )` */
TEST_F(StartTest, failsWhenTaskStartFails) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(false));

    EXPECT_CALL(taskMockImpl, start())
        .WillOnce(Return(false));

    EXPECT_FALSE(planner.start(testAdapter));
}

/* Krok 3: Przechodzi wszystkie warunki (sukces) */
TEST_F(StartTest, succeedsWhenTaskStartsSuccessfully) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(false));

    EXPECT_CALL(taskMockImpl, start())
        .WillOnce(Return(true));

    EXPECT_TRUE(planner.start(testAdapter));
}

/*-----------------------------------------------------------*/

/* TESTY: stop() */
using StopTest = ScurveTesting;

/* Krok 1: Wychodzi na `if ( !taskHandle.isRunning() )` */
TEST_F(StopTest, succeedsImmediatelyIfNotRunning) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(false));

    EXPECT_TRUE(planner.stop());
}

/* Krok 2: Wychodzi na `if ( !taskHandle.join() )` */
TEST_F(StopTest, failsIfTaskJoinFails) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(true));

    EXPECT_CALL(taskMockImpl, join())
        .WillOnce(Return(false));

    EXPECT_FALSE(planner.stop());
}

/* Krok 3: Przechodzi wszystkie warunki (sukces) */
TEST_F(StopTest, succeedsIfTaskJoinSucceeds) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(true));

    EXPECT_CALL(taskMockImpl, join())
        .WillOnce(Return(true));

    EXPECT_TRUE(planner.stop());
}

/*-----------------------------------------------------------*/

/* TESTY: pause() / resume() */
using ControlBitsTest = ScurveTesting;

/* Bity pause/resume z domyślnego układu rodzic -> dziecko (fromMissionEvent). */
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

/* TESTY: enqueue() oraz obsługa MAXBUFFOR */
using EnqueueTest = ScurveTesting;

/* Test podstawowy: przyjęcie ruchu */
TEST_F(EnqueueTest, successfullyQueuesMotion) {
    moveBlock_t motion{};
    EXPECT_TRUE(planner.enqueue(motion));
}

/* Test integracyjny bufora: zapełnianie krok po kroku */
TEST_F(EnqueueTest, fillsBufferAndRejectsExcess) {
    moveBlock_t motion{};

    /* Zapełniamy do limitu (MAXBUFFOR = 64) */
    for (int i = 0; i < 64; ++i) {
        EXPECT_TRUE(planner.enqueue(motion)) << "Powinno dodać element na indeksie " << i;
    }

    /* Bufor jest pełny, test pierwszego warunku w enqueue(): if(movesQ.full()) */
    EXPECT_FALSE(planner.enqueue(motion)) << "Element 65 powinien zostać odrzucony!";
}

/*-----------------------------------------------------------*/

/* TESTY LOGIKI: Pętla Taska (Dzięki staticMethodsTaskMOCK wreszcie to możliwe!) */
using TaskLoopTest = ScurveTesting;

/* Testujemy, czy funkcja Taska zatrzyma się, gdy `stopRequested()` zwróci true */
TEST_F(TaskLoopTest, taskExitsOnStopRequest) {
    auto& execution = this->execution();
    /* Pętla sprawdza stopRequested() jako pierwsze - przy true kończy się od razu. */
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(true));
    EXPECT_CALL(execution, waitForMissionEvents(_, _)).Times(0);

    runTask();
}

/* Jedna iteracja z pustą kolejką: brak pauzy -> yield -> stop. */
TEST_F(TaskLoopTest, emptyQueueYieldsUntilStop) {
    auto& execution = this->execution();
    testing::InSequence seq;
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(false));
    EXPECT_CALL(execution, waitForMissionEvents(_, _)).WillOnce(Return(false));
    EXPECT_CALL(execution, yield());
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(true));

    runTask();
}
