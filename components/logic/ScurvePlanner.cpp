#include <cmath>

template< class InMove, class Mission_t >
bool ScurvePlanner<InMove, Mission_t>::MotionGenerator::begin(const InMove &move)
{
    running = false;
    if (move.steps == 0 || std::isnan(move.steps) || move.traversalSpeed <= 0) return false;

    dir  = move.steps < 0;
    ltot = std::isinf(move.steps) ? SPIN_FOREVER_STEPS : std::fabs(move.steps);
    total = static_cast<uint32_t>(std::lround(ltot));
    if (total == 0) return false;

    am = move.maxAcc;
    vo = move.startSpeed;
    ve = move.endSpeed;

    /* A move too short for the traversal speed: Scurve lowers the speed in steps of 0.1 until the
     * move fits, on every call. Lower it once here instead ( acceleration + deceleration from and
     * to rest take vs^2 / am steps ). */
    vs = move.traversalSpeed;
    const double fittingSpeed = 0.99 * std::sqrt(ltot * am);
    if (vs > fittingSpeed) vs = fittingSpeed;

    /* acs / ace are the accelerations at the start / end of the curve: 0 from rest to rest. */
    ct = calc.motion(vs, am, vo, 0, ltot, ve, 0, 0).ct;
    t = 0;
    emitted = 0;
    running = true;
    return true;
}

template< class InMove, class Mission_t >
motionBlock_t ScurvePlanner<InMove, Mission_t>::MotionGenerator::next()
{
    if (!running) return {};
    if (emitted >= total) {
        running = false;
        return {};
    }

    t += static_cast<double>(SLICE_TICKS) / TICKS_PER_SECOND;

    /* Past the curve time Scurve returns 0, the move is then at its end. */
    const double position = (t >= ct) ? ltot : calc.motion(vs, am, vo, 0, ltot, ve, 0, t).sr;

    long target = std::lround(position);
    if (target < static_cast<long>(emitted)) target = emitted;
    if (target > static_cast<long>(total))   target = total;

    uint32_t steps = static_cast<uint32_t>(target) - emitted;
    if (steps > MAX_SLICE_STEPS) steps = MAX_SLICE_STEPS;
    emitted += steps;

    /* No step in this slice: a pause of the whole slice. */
    if (steps == 0) return motionBlock_t{ SLICE_TICKS, 0, dir };
    return motionBlock_t{ SLICE_TICKS / steps, steps, dir };
}

/*-----------------------------------------------------------*/

template< class InMove, class Mission_t >
void ScurvePlanner<InMove, Mission_t>::scurveTask(typename Mission_t::Execution &execution, void *arg)
{
    auto* instance = static_cast<ScurvePlanner*>(arg);
    auto& movesQ = instance->movesQ;
    auto& motionsQ = instance->motionsQ;
    auto& generator = instance->taskGenerator;

    while (!execution.stopRequested()) {
        if (execution.waitForMissionEvents(FromMissionEvent::pauseMission, 0)) {
            /* Sleeps until resume(). stop() wakes the wait too, a paused task must be able to end. */
            bool resumed = false;
            while (!resumed) {
                if (execution.stopRequested()) return;
                resumed = execution.waitForMissionEvents(FromMissionEvent::resumeMission, Mission_t::MAX_DELAY);
            }
        }

        if (generator.active()) {
            /* Nobody takes the motions yet - wait instead of spinning. */
            if (motionsQ.full()) {
                execution.waitMS(FULL_QUEUE_WAIT_MS);
                continue;
            }
            if (const auto motion = generator.next(); motion.ticks != 0 || motion.steps != 0) {
                motionsQ.push(motion);
            }
            continue;
        }

        InMove move;
        if (movesQ.pop(move)) {
            generator.begin(move);
        } else {
            execution.waitMS(FULL_QUEUE_WAIT_MS);
        }
    }
}

template< class InMove, class Mission_t >
ScurvePlanner<InMove, Mission_t>::ScurvePlanner(uint32_t stackSize, uint32_t priority)
    : task(&ScurvePlanner::scurveTask, this, stackSize, priority)
{}

template< class InMove, class Mission_t >
motionBlock_t ScurvePlanner<InMove, Mission_t>::calculateFrequency(const InMove &move)
{
    if (!callerGenerator.active() && !callerGenerator.begin(move)) return {};
    return callerGenerator.next();
}

template< class InMove, class Mission_t >
motionBlock_t ScurvePlanner<InMove, Mission_t>::recieve()
{
    motionBlock_t motion{};
    if (!motionsQ.pop(motion)) return {};
    return motion;
}

template< class InMove, class Mission_t >
bool ScurvePlanner<InMove, Mission_t>::stop()
{
    if (task.isRunning() && !task.join()) return false;

    /* The task is gone - nobody else touches the queues now. */
    movesQ.clear();
    motionsQ.clear();
    taskGenerator.reset();
    callerGenerator.reset();
    return true;
}

template< class InMove, class Mission_t >
bool ScurvePlanner<InMove, Mission_t>::start()
{
    if (task.isRunning()) return false;
    return task.start();
}

template< class InMove, class Mission_t >
bool ScurvePlanner<InMove, Mission_t>::pause()
{
    if (!task.notifyExecution(FromMissionEvent::pauseMission)) return false;
    return true;
}

template< class InMove, class Mission_t >
bool ScurvePlanner<InMove, Mission_t>::resume()
{
    if (!task.notifyExecution(FromMissionEvent::resumeMission)) return false;
    return true;
}

template< class InMove, class Mission_t >
bool ScurvePlanner<InMove, Mission_t>::enqueue(const InMove &motion)
{
    return movesQ.push(motion);
}
