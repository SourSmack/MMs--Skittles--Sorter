#pragma once

#include <cstdint>
#include "etl/string_view.h"

/**
 * One colour as the sensor sees it in the closed chamber: the parts of red, green and blue in 1000
 * ( together about 1000 ), so the brightness doesn't matter. All 0 = not measured yet, never matched.
 */
struct ColorReference {
    etl::string_view name ;
    uint16_t red { 0 } , green { 0 } , blue { 0 } ;

    constexpr bool measured() const { return red || green || blue ; }
};
