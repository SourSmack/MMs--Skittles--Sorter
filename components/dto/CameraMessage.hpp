#pragma once

#include "Message.hpp"

#define CAMERA_WORD_SIZE  32


/**
 * Ready-made text payload: one word from the camera, at most 32 characters. It is trivially
 * copyable, so frames go straight into `text`. There is no '\0' at the end, the number of received
 * characters is CameraMessage::writtenBytes().
 */
struct CameraWord {
    char text[ CAMERA_WORD_SIZE ] ;
};

/**
 * Text message of the camera, ended with '\n' ( not stored ) or after 32 characters.
 */
using CameraMessage = Agua::Message< CameraWord , '\n' > ;
