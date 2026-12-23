#include "EngineConcept.hpp"
#include "EventGroupConcept.hpp"
#include "ObstructionSensorConcept.hpp"
#include "PlannerConcept.hpp"
#include "SignallingSensorConcept.hpp"
#include "StepperConcept.hpp"
#include "TaskConcept.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "etl/optional.h"
#include "etl/string_view.h"
#include "etl/byte.h"
#include "Mission.hpp"          /* default event layouts */
#include "Message.hpp"
#include <algorithm>
#include <format>
#include <string_view>
#include <random>

template <class T, class N>
class EventGroupMockImpl {
public:
    MOCK_METHOD((etl::optional<T>), At, (const uint32_t idx));
    MOCK_METHOD((bool), waitBits, (const uint32_t message, const uint32_t delay));
};

template <class T, class N>
inline EventGroupMockImpl<T, N> eventGroupMockImpl;

template <class T, class N>
class EventGroupMOCK {
public:
    using GroupType = T;
    using MembersType = N;

    static etl::optional<EventGroupMOCK> create(T& p_eventGroup, const uint32_t flagsBits) {
        return EventGroupMOCK{};
    }

    etl::optional<T> At(const uint32_t idx) {
        return eventGroupMockImpl<T, N>.At(idx);
    }

    etl::optional<N> operator[](const uint32_t idx) {
        return At(idx);
    }

    bool waitBits(const uint32_t message, const uint32_t delay) {
        return eventGroupMockImpl<T, N>.waitBits(message, delay);
    }

    inline static uint32_t MAX_DELAY { 1000 };
};

struct DummyGroup {};
struct DummyMember {};
struct SlideDummyGroup {};
struct SlideDummyMember {};
static_assert(EventGroupConcept<EventGroupMOCK<EventGroupHandle_t, EventBits_t>>);

/* Static "this task" utilities that stay static in Mission (waitMS / yield). */
class StaticTaskMOCK {
public:
    MOCK_METHOD((void), waitMS, (const uint32_t ms));
    MOCK_METHOD((void), yield, ());
};
inline StaticTaskMOCK staticMethodsTaskMOCK;

class TaskMockImpl {
public:
    MOCK_METHOD((bool), notifyExecution, (const uint32_t message));
    MOCK_METHOD((bool), requestExecutionStop, ());
    MOCK_METHOD((bool), join, ());
    MOCK_METHOD((bool), start, ());
    MOCK_METHOD((bool), isRunning, ());
    MOCK_METHOD((bool), waitForExecutionEvents, (const uint32_t mask, const uint32_t ms));
};
inline TaskMockImpl taskMockImpl;

/* Same event-layout template parameters as Mission; TaskMOCK = defaults. */
template <class FromMission = fromMissionEvent, class FromExecution = fromExecutionEvent>
class BasicTaskMOCK {
public:
    using fromMissionEvent = FromMission;
    using fromExecutionEvent = FromExecution;

    /* Execution's view of the task - a per-object mock, scripted by the test. */
    class Execution {
    public:
        MOCK_METHOD((bool), stopRequested, ());
        MOCK_METHOD((bool), waitForMissionEvents, (const FromMission mask, const uint32_t delay));
        MOCK_METHOD((bool), notifyMission, (const FromExecution event));
        MOCK_METHOD((void), waitMS, (const uint32_t ms));
        MOCK_METHOD((void), yield, ());
    };

    BasicTaskMOCK(void (*p_entry)(Execution&, void* arg), void* p_arg, const uint32_t stackSize, const uint32_t priority)
        : entry(p_entry), arg(p_arg) {}

    /* Runs the entry point exactly as the owner bound it (function + `this`), with the mock execution. */
    void runEntry() { entry(execution, arg); }

    void (*entry)(Execution&, void*) { nullptr };
    void* arg { nullptr };
    Execution execution;

    /* Typed API forwards raw bits to the shared impl, so expectations stay on uint32_t. */
    bool notifyExecution(const FromMission message) { return taskMockImpl.notifyExecution(message.bits); }
    bool requestExecutionStop() { return taskMockImpl.requestExecutionStop(); }
    bool join() { return taskMockImpl.join(); }
    bool start() { return taskMockImpl.start(); }
    bool isRunning() { return taskMockImpl.isRunning(); }
    bool waitForExecutionEvents(const FromExecution mask, const uint32_t ms) { return taskMockImpl.waitForExecutionEvents(mask.bits, ms); }

    static void yield() { staticMethodsTaskMOCK.yield(); }
    static void waitMS(const uint32_t ms) { staticMethodsTaskMOCK.waitMS(ms); }

    inline static uint32_t MAX_DELAY { 10000 };
};
using TaskMOCK = BasicTaskMOCK<>;
static_assert(TaskConcept<TaskMOCK>);

/* Sensor with its own event group (like Transoptor) - separate mock impl from the shared event flags. */
class SensorMOCK {
public:
    using eventGroup_t = EventGroupMOCK<SlideDummyGroup, SlideDummyMember>;
    static constexpr uint32_t obstructionDetected { 1u << 0 };

    MOCK_METHOD((bool), turnOn, ());
    MOCK_METHOD((bool), turnOff, ());
    MOCK_METHOD((uint32_t), getSample, (), (const));
    MOCK_METHOD((bool), stopListeningIT, ());
    MOCK_METHOD((bool), listenIT, ());

    eventGroup_t& eventGroup() { return group; }

private:
    eventGroup_t group;
};
static_assert(ObstructionSensorConcept<SensorMOCK>, "SensorMOCK doesn't meet concept requirments \n");

/* Sensor with its own event group (like Camera) - separate mock impl from the shared event flags. */
class SignallingSensorMOCK : public SensorMOCK {
public:
    struct Word { char text[32]; };
    using message_t    = Agua::Message<Word, '\n'>;
    using eventGroup_t = EventGroupMOCK<DummyGroup, DummyMember>;
    static constexpr uint32_t inputDetectedBit { 1u << 0 };
    static constexpr uint32_t transferFailedBit { 1u << 3 };

    MOCK_METHOD((message_t), getSample, (), (const));   /* hides the one of SensorMOCK */

    eventGroup_t& eventGroup() { return group; }

    /* Message as received from the camera. */
    static message_t messageOf(const etl::string_view text) {
        message_t message{};
        const auto space = message.writableSpace();
        const auto size  = std::min(text.size(), space.size());
        std::transform(text.begin(), text.begin() + size, space.begin(), [](const char c) { return static_cast<etl::byte>(c); });
        message.addWrittenBytes(static_cast<uint16_t>(size));
        return message;
    }

private:
    eventGroup_t group;
};
static_assert(SignallingSensorConcept<SignallingSensorMOCK>, "SignallingSensorMOCK doesn't meet concept requirments \n");

class PlannerMockImpl {
public:
    MOCK_METHOD((motionBlock_t), calculateFrequency, (const moveBlock_t& move));
    MOCK_METHOD((motionBlock_t), recieve, ());
    MOCK_METHOD((bool), stop, ());
    MOCK_METHOD((bool), start, ());
    MOCK_METHOD((void), enqueue, (const moveBlock_t& move));
};
inline PlannerMockImpl plannerMockImpl;

class PlannerMOCK {
public:
    static etl::optional<PlannerMOCK> create() {
        return PlannerMOCK{};
    }

    motionBlock_t calculateFrequency(const moveBlock_t& move) { return plannerMockImpl.calculateFrequency(move); }
    motionBlock_t recieve() { return plannerMockImpl.recieve(); }
    bool stop() { return plannerMockImpl.stop(); }
    bool start() { return plannerMockImpl.start(); }
    void enqueue(const moveBlock_t& move) { plannerMockImpl.enqueue(move); }
};
static_assert(PlannerConcept<PlannerMOCK>, "PlannerMOCK doesn't meet concept requirments \n");

class StepperMockImpl {
public:
    MOCK_METHOD((void), enqueue, (const motionBlock_t motion));
    MOCK_METHOD((bool), stop, ());
    MOCK_METHOD((bool), start, ());
};
inline StepperMockImpl stepperMockImpl;

class StepperMOCK {
public:
    static etl::optional<StepperMOCK> create(const uint16_t step, const uint16_t dir) {
        return StepperMOCK{};
    }

    void enqueue(const motionBlock_t motion) { stepperMockImpl.enqueue(motion); }
    bool stop() { return stepperMockImpl.stop(); }
    bool start() { return stepperMockImpl.start(); }
};
static_assert(StepperConcept<StepperMOCK>, "StepperMOCK doesn't meet concept requirments \n");

class EngMockImpl {
public:
    MOCK_METHOD((bool), isRunning, (), (const));
    MOCK_METHOD((long), position, ());
    MOCK_METHOD((bool), start, ());
    MOCK_METHOD((bool), stop, ());
    MOCK_METHOD((void), moveImpl, (const moveBlock_t& move, const moveInfo_t flags, const int wait));
    MOCK_METHOD((void), moveToImpl, (const moveBlock_t& move, const moveInfo_t flags, const int wait));
    MOCK_METHOD((void), moveToCupImpl, (const moveBlock_t& move, const moveInfo_t flags, const int wait));
};
inline EngMockImpl engMockImpl;

template <class T, class N, class M>
class EngMOCK {
public:
    using Planner = T;
    using Stepper = N;
    using Task = M;

    static etl::optional<EngMOCK> create(const int8_t stepPin, const int8_t dirPin, Planner& planner, Stepper& engine) {
        return EngMOCK{};
    }

    bool isRunning() const { return engMockImpl.isRunning(); }
    long position() { return engMockImpl.position(); }
    bool start() { return engMockImpl.start(); }
    bool stop() { return engMockImpl.stop(); }

    void move(const moveBlock_t& move, const moveInfo_t flags = {}, const int wait = 0) { moveImpl(move, flags, wait); }
    void moveImpl(const moveBlock_t& move, const moveInfo_t flags, const int wait) { engMockImpl.moveImpl(move, flags, wait); }

    void moveTo(const moveBlock_t& move, const moveInfo_t flags = {}, const int wait = 0) { moveToImpl(move, flags, wait); }
    void moveToImpl(const moveBlock_t& move, const moveInfo_t flags, const int wait) { engMockImpl.moveToImpl(move, flags, wait); }

    void moveToCup(const moveBlock_t& move, const moveInfo_t flags = {}, const int wait = 0) { moveToCupImpl(move, flags, wait); }
    void moveToCupImpl(const moveBlock_t& move, const moveInfo_t flags, const int wait) { engMockImpl.moveToCupImpl(move, flags, wait); }
};
static_assert(EngineConcept<EngMOCK<PlannerMOCK, StepperMOCK, TaskMOCK>>, "EngMOCK does not meet concept requirments\n");
