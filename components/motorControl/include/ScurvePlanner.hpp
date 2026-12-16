#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include <etl/circular_buffer.h>
#include <etl/optional.h>

#include "moveStructures.hpp"
#include "Mission.hpp"
#include "scurve.h"

/**
 * Planner turning moves into points of an S-curve profile, see PlannerConcept. Its own task takes
 * moves from a queue, calculates them and passes every point to a function given by the user.
 *
 * The object must never be copied or moved, because its task holds `this`. Construct it in place
 * ( e.g. etl::optional::emplace ).
 *
 * @param InMove Type of a move, e.g. moveBlock_t.
 * @param Mission_t Task type.
 *
 * Example usage:
 * @code{c}
 * void sendToMotor( const Scurve::RESULT &point ) ;
 *
 * using PlannerMission = Mission< DefaultMissionPlatformBundle , DefaultMissionBehaviourBundle > ;
 * ScurvePlanner< moveBlock_t , PlannerMission > planner { sendToMotor } ;
 *
 * planner.start() ;
 * planner.enqueue( moveBlock_t { 200 } ) ;
 * @endcode
 */
template< class InMove, class Mission_t >
class ScurvePlanner 
{
private:
    using OutMove = Scurve::RESULT;
    
    /**
     * Named bits of the task's Mission -> execution layout.
     */
    using FromMissionEvent = typename Mission_t::fromMissionEvent;
    
    static constexpr int MAXBUFFOR { 64 };
    etl::circular_buffer<InMove, MAXBUFFOR> movesQ{}; 
    
    void (*destinationEnqueue)(const OutMove &move) { nullptr };

    /**
     * Task function: calculates the queued moves. Private, so only this class binds it ( with
     * `this` ) to its own task.
     *
     * @param execution Execution's view of the task.
     * @param arg The ScurvePlanner object.
     */
    static void scurveTask(typename Mission_t::Execution &execution, void *arg);

    Mission_t task;

public:
    friend class ScurveTesting;

    static constexpr uint32_t DEFAULT_STACK_SIZE { 2048 };
    static constexpr uint32_t DEFAULT_PRIORITY   { 4 };

    /**
     * Creates the planner without starting it, see start().
     *
     * @param pDestinationEnqueue Function receiving every calculated point. It can also be given
     *   to start().
     * @param stackSize Stack size of the task.
     * @param priority Priority of the task.
     */
    explicit ScurvePlanner(void (*pDestinationEnqueue)(const OutMove &move) = nullptr,
                           uint32_t stackSize = DEFAULT_STACK_SIZE,
                           uint32_t priority  = DEFAULT_PRIORITY);

    /* The owned task holds `this` - the object must never be copied or moved.
     * Construct it in place (e.g. etl::optional::emplace). */
    ScurvePlanner(const ScurvePlanner &) = delete;
    ScurvePlanner &operator=(const ScurvePlanner &) = delete;

    /**
     * Calculates a whole move at once, in the calling task, and passes its points on one by one.
     *
     * @param move Move to calculate.
     * @param pEnqueue Function receiving the points, nullptr for the one given to the constructor
     *   or start().
     */
    void calculateFrequency(const InMove &move, void (*pEnqueue)(const OutMove &move) = nullptr);

    /**
     * Stops the task and waits until it finishes.
     *
     * @return true if the task finished or wasn't running.
     */
    bool stop();
    
    /**
     * Starts the task.
     *
     * @param enqueueAdapter New function receiving the points, nullptr keeps the current one.
     *
     * @return true if the task was started, false if it is already running or couldn't be created.
     */
    bool start(void (*enqueueAdapter)(const OutMove &move) = nullptr);

    /**
     * Sends the task a request to pause, without waiting for it.
     *
     * @return true if the request was sent.
     */
    bool pause();

    /**
     * Sends the task a request to resume, without waiting for it.
     *
     * @return true if the request was sent.
     */
    bool resume();

    /**
     * Adds a move to the queue, without blocking.
     *
     * @param motion Move to add.
     *
     * @return true if the move was added, false if the queue is full.
     */
    bool enqueue(const InMove &motion);
};


#include "../ScurvePlanner.cpp"
