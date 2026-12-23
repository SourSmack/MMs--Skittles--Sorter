#pragma once

#include "Message.hpp"

/**
 * Text payload of a colour sensor: the name of one colour, without '\0' at the end. The number of
 * characters is ColorMessage::writtenBytes().
 */
struct ColorWord {
    char text[ 16 ] ;
};

using ColorMessage = Agua::Message< ColorWord > ;
