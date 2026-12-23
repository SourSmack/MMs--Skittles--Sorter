#pragma once

/**
 * Options of a move:
 * - IrqWhenFinished: signal the end of the move. Not used yet.
 * - enqueue: add the move to the queue of the planner instead of making it at once.
 */
struct moveInfo_t 
{
    bool IrqWhenFinished : 1  ; 
    bool enqueue : 1 ;

    moveInfo_t():IrqWhenFinished(false), enqueue(false){}
    moveInfo_t(bool irq , bool enq):IrqWhenFinished(irq), enqueue(enq){}
};
