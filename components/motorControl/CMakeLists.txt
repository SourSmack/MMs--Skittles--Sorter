
if("${IDF_TARGET}" STREQUAL "linux")
    idf_component_register(
        SRCS
        INCLUDE_DIRS
            "include"  "."
        REQUIRES
            external
    )
else()
    idf_component_register(
        SRCS
            "FastAccelWrapper.cpp"
        INCLUDE_DIRS
            "include" "."
        REQUIRES
            external
            gin66__FastAccelStepper
            esp_driver_gpio
    )
endif()
