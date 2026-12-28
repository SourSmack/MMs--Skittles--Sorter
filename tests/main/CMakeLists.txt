
idf_component_register(
    SRCS
        "start_tests.cpp"
        "Sorter_test.cpp"
        "Nema_test.cpp"
        "ScurvePlanner_test.cpp"
        "Mission_test.cpp"
        "RetryPolicy_test.cpp"
        "ColorSensors_test.cpp"
    INCLUDE_DIRS
        "."
    REQUIRES
        freertos
        external
        dto
        model
        interfaces
        logic
        dal
)



include(FetchContent)
FetchContent_Declare(
  magic_enum 
  GIT_REPOSITORY https://github.com/Neargye/magic_enum
  GIT_TAG        v0.9.5
)
FetchContent_MakeAvailable(magic_enum)

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.14.0
)

set(gtest_build_tests OFF CACHE BOOL "" FORCE)
set(gmock_build_tests OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

target_link_libraries(${COMPONENT_LIB} PRIVATE gtest gmock magic_enum::magic_enum)
target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--whole-archive" "$<TARGET_FILE:${COMPONENT_LIB}>" "-Wl,--no-whole-archive"
    "-Wl,--wrap=xTaskCreatePinnedToCore"
    "-Wl,--wrap=vTaskDelay"
    "-Wl,--wrap=xTaskGenericNotify"
    "-Wl,--wrap=xTaskGenericNotifyWait"
    "-Wl,--wrap=vPortYield"
    "-Wl,--wrap=eTaskGetState"
    "-Wl,--wrap=vTaskDelete"
)
