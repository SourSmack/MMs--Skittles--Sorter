#pragma once

#include <cstdint>
#include "etl/optional.h"
#include "etl/string_view.h"
#include "ColorReaderConcept.hpp"

/**
 * Template of a custom colour sensor. It needs the two functions filled in and COLOR_SENSOR set to
 * ColorSensor::own in HardwareConfig.hpp. The task, the signals to the Sorter and the handling of failures are already done
 * in PolledColorSensor. See docs/own-sensor.md.
 */
class OwnColorSensor
{
public:
    /* Time between two readings. The Sorter needs a new one at least every second; the search for the
     * first candy needs them faster, best 60 ms or less. */
    static constexpr uint32_t PERIOD_MS { 50 } ;

    /**
     * Sets the sensor up: pins, bus, light. It can be called again after a failure.
     *
     * @return false if the sensor doesn't work.
     */
    bool turnOn(){
        return true ;
    }

    /**
     * Reads the colour of the candy in the chamber.
     *
     * @return Name of a cup from cupsLayout ( "red" , "orange" ... ), or "unknown" for an empty chamber.
     *   Any other word goes to the sixth cup. etl::nullopt if the reading failed, after three in a row
     *   the machine stops. The returned text has to stay valid, like a string literal.
     */
    etl::optional< etl::string_view > readColor(){
        return etl::string_view { "unknown" } ;
    }
};

static_assert( ColorReaderConcept< OwnColorSensor > , "OwnColorSensor needs PERIOD_MS, turnOn() and readColor() as in the template" ) ;
