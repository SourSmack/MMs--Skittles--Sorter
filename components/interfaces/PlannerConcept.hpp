#pragma once

#include <concepts>
#include "MotionBlock.hpp"
#include "MoveBlock.hpp"

/**
 * Planner turning moves into motions, see ScurvePlanner. It either returns motions
 * ( calculateFrequency() and recieve() ) or passes them on by itself ( calculateFrequency()
 * returning void ).
 */
template<class T>
concept PlannerConcept = requires( T Planner , T ConstPlanner , 
                                    const moveBlock_t &move ){

    { Planner.stop() }          -> std::same_as< bool > ;
    { Planner.start() }         -> std::same_as< bool > ;
    { Planner.enqueue( move ) } ;
    requires (requires {
        { Planner.calculateFrequency( move ) } -> std::same_as< motionBlock_t > ;
        { Planner.recieve() }                  -> std::same_as< motionBlock_t > ;
    } || requires {
        { Planner.calculateFrequency( move ) } -> std::same_as< void > ;
    });
    
};
