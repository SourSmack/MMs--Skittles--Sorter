#include "ConceptsConfig.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "mocks.hpp"
#include "ScurvePlanner.hpp"
#include "moveStructures.hpp"
#include <cmath>
#include <limits>
#include <vector>

using ::testing::Return;
using ::testing::_;
using ::testing::AtLeast;
using ::testing::Mock;

using Planner = ScurvePlanner<moveBlock_t, TaskMOCK>;

/*-----------------------------------------------------------*/

/* Fixture Główne */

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

/* TESTY: start() */
using StartTest = ScurveTesting;

TEST_F(StartTest, failsWhenTaskIsAlreadyRunning) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(true));

    EXPECT_FALSE(planner.start());
}

/* Krok 2: Wychodzi na `if ( !taskHandle.start() )` */
TEST_F(StartTest, failsWhenTaskStartFails) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(false));

    EXPECT_CALL(taskMockImpl, start())
        .WillOnce(Return(false));

    EXPECT_FALSE(planner.start());
}

/* Krok 3: Przechodzi wszystkie warunki (sukces) */
TEST_F(StartTest, succeedsWhenTaskStartsSuccessfully) {
    EXPECT_CALL(taskMockImpl, isRunning())
        .WillOnce(Return(false));

    EXPECT_CALL(taskMockImpl, start())
        .WillOnce(Return(true));

    EXPECT_TRUE(planner.start());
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

/* Jedna iteracja z pustą kolejką: brak pauzy -> czekanie ( nie kręci się w miejscu ) -> stop. */
TEST_F(TaskLoopTest, emptyQueueWaitsUntilStop) {
    auto& execution = this->execution();
    testing::InSequence seq;
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(false));
    EXPECT_CALL(execution, waitForMissionEvents(_, _)).WillOnce(Return(false));
    EXPECT_CALL(execution, waitMS(_));
    EXPECT_CALL(execution, stopRequested()).WillOnce(Return(true));

    runTask();
}

/* Ruch z kolejki: task liczy ruchy, recieve() oddaje je w kolejności, a na końcu pusty ruch. */
TEST_F(TaskLoopTest, queuedMoveComesOutOfRecieve) {
    auto& execution = this->execution();
    ASSERT_TRUE(planner.enqueue(moveBlock_t{ 10 }));

    /* Odbiorca ( jak zadanie Nema ) zabiera ruchy, gdy task czeka na miejsce w kolejce. */
    uint32_t steps = 0;
    auto drain = [&] { while (auto motion = planner.recieve()) steps += motion.steps; };

    /* Pierwszy obrót pobiera ruch, kolejne liczą plasterki ( dużo zapasu ) , potem stop. */
    int turns = 0;
    EXPECT_CALL(execution, stopRequested()).WillRepeatedly(testing::Invoke([&] { return ++turns > 500; }));
    EXPECT_CALL(execution, waitForMissionEvents(_, _)).WillRepeatedly(Return(false));
    EXPECT_CALL(execution, waitMS(_)).WillRepeatedly(testing::InvokeWithoutArgs(drain));

    runTask();
    drain();

    EXPECT_EQ(steps, 10u);
    EXPECT_FALSE(planner.recieve()) << "Pusta kolejka -> pusty ruch";
}

/*-----------------------------------------------------------*/

/* TESTY: calculateFrequency() - ruchy dla kolejki FastAccelStepper */
using MotionTest = ScurveTesting;

/* Zbiera wszystkie ruchy jednego przesunięcia ( z limitem, gdyby się nie kończyło ). */
static std::vector<motionBlock_t> motionsOf(Planner &planner, const moveBlock_t &move, size_t limit = 100000) {
    std::vector<motionBlock_t> motions;
    while (motions.size() < limit) {
        auto motion = planner.calculateFrequency(move);
        if (!motion) break;
        motions.push_back(motion);
    }
    return motions;
}

/* Suma kroków równa długości ruchu, także po zaokrągleniu ( 33.33 kroku = 60° ). */
TEST_F(MotionTest, stepsSumUpToTheMove) {
    for (const double length : { 33.0, 167.0, 200.0 / 6.0 , 1.0 }) {
        uint32_t steps = 0;
        for (const auto &motion : motionsOf(planner, moveBlock_t{ length })) {
            steps += motion.steps;
            EXPECT_FALSE(motion.dir);
        }
        EXPECT_EQ(steps, static_cast<uint32_t>(std::lround(length))) << "Ruch " << length;
    }
}

/* Każdy ruch mieści się w limitach kolejki FastAccelStepper ( 16 bit ticks, 8 bit steps, >= 200 us ). */
TEST_F(MotionTest, motionsMeetQueueLimits) {
    const auto motions = motionsOf(planner, moveBlock_t{ 5000, 0, 20000, 30000, 0, 20000 });
    ASSERT_FALSE(motions.empty());
    for (const auto &motion : motions) {
        EXPECT_LE(motion.ticks, 65535u);
        EXPECT_LE(motion.steps, 255u);
        EXPECT_GE(motion.steps == 0 ? motion.ticks : motion.ticks * motion.steps, 3200u);
    }
}

/* Ujemny ruch: kierunek wstecz, ta sama liczba kroków. */
TEST_F(MotionTest, negativeMoveGoesBackwards) {
    uint32_t steps = 0;
    for (const auto &motion : motionsOf(planner, moveBlock_t{ -67 })) {
        steps += motion.steps;
        EXPECT_TRUE(motion.dir);
    }
    EXPECT_EQ(steps, 67u);
}

/* Ruch o 0 kroków ( np. do kubka, w którym już jesteśmy ) kończy się od razu. */
TEST_F(MotionTest, zeroMoveEndsAtOnce) {
    EXPECT_FALSE(planner.calculateFrequency(moveBlock_t{ 0 }));
}

/* Nieskończony ruch ( bazowanie ) nie kończy się: przyspiesza i ciągle daje kroki. */
TEST_F(MotionTest, infiniteMoveKeepsGoing) {
    const moveBlock_t spin{ std::numeric_limits<double>::infinity() };
    uint32_t steps = 0;
    for (int i = 0; i < 1000; ++i) {
        auto motion = planner.calculateFrequency(spin);
        ASSERT_TRUE(motion) << "Skończył się po " << i << " ruchach";
        steps += motion.steps;
    }
    /* 1000 x 4 ms = 4 s: po rozpędzeniu ~200 kroków / s. */
    EXPECT_GT(steps, 400u);
}

/* Prędkość nie przekracza zadanej: w żadnym plasterku więcej kroków niż 200 / s * 4 ms + 1. */
TEST_F(MotionTest, speedStaysAtTraversalSpeed) {
    for (const auto &motion : motionsOf(planner, moveBlock_t{ 1000 })) {
        EXPECT_LE(motion.steps, 2u);
    }
}

/* stop() porzuca rozpoczęty ruch - następny zaczyna się od nowa. */
TEST_F(MotionTest, stopDropsTheMoveInProgress) {
    EXPECT_CALL(taskMockImpl, isRunning()).WillOnce(Return(false));
    for (int i = 0; i < 50; ++i) planner.calculateFrequency(moveBlock_t{ 100 });
    planner.stop();

    uint32_t steps = 0;
    for (const auto &motion : motionsOf(planner, moveBlock_t{ 33 })) steps += motion.steps;
    EXPECT_EQ(steps, 33u);
}
