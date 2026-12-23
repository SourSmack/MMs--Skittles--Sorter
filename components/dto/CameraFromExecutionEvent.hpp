#pragma once

#include <cstdint>
#include "BitMaskOperations.hpp"

/**
 * Execution -> Mission layout of the camera's UART: Camera's own bit `inputDetected` and the bits
 * Courier and Mission need.
 */
struct CameraFromExecutionEvent : BitMaskOperations< CameraFromExecutionEvent > {
    using BitMaskOperations::BitMaskOperations ;
    static const CameraFromExecutionEvent inputDetected , freeEventBits , transferExhaustion , executionPaused , missionFinished , reservedEventBits ;
};
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::inputDetected      { 1u << 0 } ;
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::freeEventBits      { 0x007FFFE6u } ;
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::transferExhaustion { 1u << 3 } ;
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::executionPaused    { 1u << 4 } ;
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::missionFinished    { 1u << 23 } ;
inline constexpr CameraFromExecutionEvent CameraFromExecutionEvent::reservedEventBits  { 0xFF000000u } ; /* top 8 bits of a FreeRTOS event group */
static_assert( ( uint64_t{ CameraFromExecutionEvent::inputDetected.bits } + CameraFromExecutionEvent::freeEventBits.bits + CameraFromExecutionEvent::transferExhaustion.bits + CameraFromExecutionEvent::executionPaused.bits + CameraFromExecutionEvent::missionFinished.bits + CameraFromExecutionEvent::reservedEventBits.bits ) == 0xFFFFFFFFu ,
               "CameraFromExecutionEvent bits must cover all 32 bits and not overlap" ) ;
