template< class InMove, class Mission_t >
void ScurvePlanner<InMove, Mission_t>::scurveTask(typename Mission_t::Execution &execution, void *arg)
{
    auto* instance = static_cast<ScurvePlanner*>(arg);
    auto& movesQ = instance->movesQ;
    auto& destinationEnqueue = instance->destinationEnqueue;
    
    while (!execution.stopRequested()) {
        if (execution.waitForMissionEvents(FromMissionEvent::pauseMission, 0)) {
            while (execution.waitForMissionEvents(FromMissionEvent::resumeMission, 0)) {
                execution.yield();
            } 
        }
        if (!movesQ.empty()) {
            instance->calculateFrequency(movesQ.front(), destinationEnqueue);
            movesQ.pop();
        } else {
            execution.yield();
        }
    }
}

template< class InMove, class Mission_t >
ScurvePlanner<InMove, Mission_t>::ScurvePlanner(void (*pDestinationEnqueue)(const OutMove &move),
                                                uint32_t stackSize,
                                                uint32_t priority)
    : destinationEnqueue(pDestinationEnqueue),
      task(&ScurvePlanner::scurveTask, this, stackSize, priority)
{}

template< class InMove, class Mission_t >
void ScurvePlanner<InMove, Mission_t>::calculateFrequency(const InMove &move, void (*pEnqueue)(const OutMove &move))
{
    static Scurve calc{}; 
    const auto destinationEnqueue = (pEnqueue) ? pEnqueue : ScurvePlanner::destinationEnqueue;  

    double time { 0 };
    OutMove res;
    
    do{
        res = calc.motion(
            move.traversalSpeed,
            move.maxAcc,       
            move.startSpeed,    
            move.startAcc,      
            move.steps,         
            move.endSpeed,      
            move.endAcc,        
            time                
        );

        time += 0.1;
        destinationEnqueue(res);
    }while ( time < res.ct ) ;
}

template< class InMove, class Mission_t >
bool ScurvePlanner<InMove, Mission_t>::stop()
{
    if (!task.isRunning()) return true;
    if (!task.join()) return false;
    return true;
}

template< class InMove, class Mission_t >
bool ScurvePlanner<InMove, Mission_t>::start(void (*enqueueAdapter)(const OutMove &move))
{
    if (task.isRunning()) return false;

    if (enqueueAdapter != nullptr) {
        destinationEnqueue = enqueueAdapter;
    }

    if (!task.start()) {
        return false;
    } 
    return true; 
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
    if (movesQ.full()) return false;

    movesQ.push(motion);
    return true;
}
