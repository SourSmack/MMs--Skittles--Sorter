if("${IDF_TARGET}" STREQUAL "linux")
    idf_component_register(
        INCLUDE_DIRS "."
        REQUIRES dto interfaces external
    )
else()
    idf_component_register(
        SRCS "FastAccelWrapper.cpp"
        INCLUDE_DIRS "."
        REQUIRES
            dto
            interfaces
            external
            gin66__FastAccelStepper
            esp_driver_gpio
    )
endif()
