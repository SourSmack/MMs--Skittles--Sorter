#pragma once

#include "BitMaskOperations.hpp"

/**
 * Mission -> execution layout of Nema's task: Nema's own bit `plannersQueueFull` and the bits
 * Mission needs.
 */
struct NemaFromMissionEvent : BitMaskOperations< NemaFromMissionEvent > {
    using BitMaskOperations::BitMaskOperations ;
    static const NemaFromMissionEvent plannersQueueFull , freeEventBits , stopMission , pauseMission , resumeMission ;
};
inline constexpr NemaFromMissionEvent NemaFromMissionEvent::plannersQueueFull { 1u << 0 } ;
inline constexpr NemaFromMissionEvent NemaFromMissionEvent::freeEventBits     { 0x1FFFFFFEu } ;
inline constexpr NemaFromMissionEvent NemaFromMissionEvent::stopMission       { 1u << 29 } ;
inline constexpr NemaFromMissionEvent NemaFromMissionEvent::pauseMission      { 1u << 30 } ;
inline constexpr NemaFromMissionEvent NemaFromMissionEvent::resumeMission     { 1u << 31 } ;
