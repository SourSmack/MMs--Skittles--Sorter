#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include <cstdint>
#include <etl/queue_spsc_atomic.h>
#include <etl/optional.h>

#include "moveStructures.hpp"
#include "Mission.hpp"
#include "scurve.h"

/**
 * Planner turning moves into motions for a stepper, see PlannerConcept. A move is sampled on an
 * S-curve profile ( scurve.h ) every SLICE_TICKS and every slice becomes one motionBlock_t: the
 * steps made in the slice and the ticks between them. The motions meet the limits of the
 * FastAccelStepper queue: at most 255 steps, at most 65535 ticks, at least 3200 ticks per motion.
 *
 * Two ways to get the motions:
 * - calculateFrequency() - in the calling task, one motion per call.
 * - enqueue() + recieve() - the planner's own task calculates the queued moves, recieve() takes
 *   the motions in another task.
 *
 * The object must never be copied or moved, because its task holds `this`. Construct it in place
 * ( e.g. etl::optional::emplace ).
 *
 * @param InMove Type of a move, e.g. moveBlock_t.
 * @param Mission_t Task type.
 *
 * Example usage:
 * @code{c}
 * using PlannerMission = Mission< DefaultMissionPlatformBundle , DefaultMissionBehaviourBundle > ;
 * ScurvePlanner< moveBlock_t , PlannerMission > planner {} ;
 *
 * while ( auto motion = planner.calculateFrequency( moveBlock_t { 200 } ) )
 *     stepper.enqueue( motion ) ;
 * @endcode
 */
template< class InMove, class Mission_t >
class ScurvePlanner
{
public:
    friend class ScurveTesting;

    static constexpr uint32_t DEFAULT_STACK_SIZE { 4096 };
    static constexpr uint32_t DEFAULT_PRIORITY   { 4 };

    /* Length of one motion: 4 ms at the 16 MHz clock of FastAccelStepper, fits 16 bits. */
    static constexpr uint32_t TICKS_PER_SECOND { 16000000u };
    static constexpr uint32_t SLICE_TICKS      { 64000u };
    static constexpr uint32_t MAX_SLICE_STEPS  { 255u };

    /* Length used for a move of infinite steps: about 58 days at 200 steps / s. */
    static constexpr double SPIN_FOREVER_STEPS { 1e9 };

    /**
     * Creates the planner without starting its task, see start().
     *
     * @param stackSize Stack size of the task.
     * @param priority Priority of the task.
     */
    explicit ScurvePlanner(uint32_t stackSize = DEFAULT_STACK_SIZE,
                           uint32_t priority  = DEFAULT_PRIORITY);

    /* The owned task holds `this` - the object must never be copied or moved.
     * Construct it in place (e.g. etl::optional::emplace). */
    ScurvePlanner(const ScurvePlanner &) = delete;
    ScurvePlanner &operator=(const ScurvePlanner &) = delete;

    /**
     * Returns the next motion of a move, calculated in the calling task. Call it again with the
     * same move until it returns an empty motion ( false ), only then a new move starts.
     *
     * @param move Move to make. 0 steps returns an empty motion at once.
     *
     * @return The next motion, an empty one when the move is finished.
     */
    motionBlock_t calculateFrequency(const InMove &move);

    /**
     * Takes the next motion calculated by the task, without blocking.
     *
     * @return The motion, an empty one when there is none yet.
     */
    motionBlock_t recieve();

    /**
     * Stops the task, waits until it finishes and drops all queued moves and motions, including
     * the move of calculateFrequency().
     *
     * @return true if the task finished or wasn't running.
     */
    bool stop();

    /**
     * Starts the task.
     *
     * @return true if the task was started, false if it is already running or couldn't be created.
     */
    bool start();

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
     * Adds a move to the queue of the task, without blocking. Its motions come from recieve().
     *
     * @param motion Move to add.
     *
     * @return true if the move was added, false if the queue is full.
     */
    bool enqueue(const InMove &motion);

private:
    /**
     * Named bits of the task's Mission -> execution layout.
     */
    using FromMissionEvent = typename Mission_t::fromMissionEvent;

    /**
     * Cuts one move into motions, slice by slice. The steps are rounded on the position, not
     * per slice, so their sum is exactly the length of the move.
     */
    class MotionGenerator {
    public:
        /**
         * Starts a move.
         *
         * @param move Move to make.
         *
         * @return false if there is nothing to make ( 0 steps or no speed ).
         */
        bool begin(const InMove &move);

        /**
         * Returns the motion of the next slice.
         *
         * @return The motion, an empty one when the move is finished.
         */
        motionBlock_t next();

        /**
         * Checks whether a move is in progress.
         *
         * @return true between begin() and the empty motion of next().
         */
        bool active() const { return running; }

        /**
         * Drops the move in progress.
         */
        void reset() { running = false; }

    private:
        Scurve calc {};
        double vs { 0 }, am { 0 }, vo { 0 }, ve { 0 }, ltot { 0 }, ct { 0 }, t { 0 };
        uint32_t total { 0 }, emitted { 0 };
        bool dir { false };
        bool running { false };
    };

    static constexpr int MAXBUFFOR { 64 };
    static constexpr int MAX_MOTIONS { 64 };
    static constexpr uint32_t FULL_QUEUE_WAIT_MS { 10 };

    /* Owner -> task: moves, task -> other task: motions ( one producer, one consumer each ). */
    etl::queue_spsc_atomic<InMove, MAXBUFFOR> movesQ{};
    etl::queue_spsc_atomic<motionBlock_t, MAX_MOTIONS> motionsQ{};

    MotionGenerator callerGenerator{};
    MotionGenerator taskGenerator{};

    /**
     * Task function: calculates the queued moves into motions. Private, so only this class binds
     * it ( with `this` ) to its own task.
     *
     * @param execution Execution's view of the task.
     * @param arg The ScurvePlanner object.
     */
    static void scurveTask(typename Mission_t::Execution &execution, void *arg);

    Mission_t task;
};


#include "../ScurvePlanner.cpp"
