#pragma once

#include "etl/string_view.h"

/**
 * One cup: the colour name the camera or sensor sends for it and the angle of the slide pointing at it.
 */
struct Cup {
    etl::string_view color ;
    double degrees ;
};
