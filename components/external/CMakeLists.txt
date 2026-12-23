if(IDF_TARGET STREQUAL "linux")
    set(PLATFORM_DRIVERS esp_linux_stubs)
    set(PLATFORM_DRIVER_TARGETS idf::esp_linux_stubs)
else()
    set(PLATFORM_DRIVERS esp_driver_gpio esp_driver_uart esp_driver_i2c)
    set(PLATFORM_DRIVER_TARGETS idf::esp_driver_gpio idf::esp_driver_uart idf::esp_driver_i2c)
endif()

idf_component_register(
    REQUIRES freertos ${PLATFORM_DRIVERS}
)

include(FetchContent)

FetchContent_Declare(
    InlineOS
    GIT_REPOSITORY https://github.com/SourSmack/InlineOS.git
    GIT_TAG        main
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    etl
    GIT_REPOSITORY https://github.com/ETLCPP/etl.git
    GIT_TAG        20.38.14
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  skip_cmake
)

# the hash is part of the command - editing the patch script makes FetchContent patch again
file(MD5 "${CMAKE_CURRENT_LIST_DIR}/patch_scurve.cmake" scurve_patch_hash)

FetchContent_Declare(
    scurve
    GIT_REPOSITORY https://github.com/grotius-cnc/s-curve-motion-planning.git
    GIT_TAG        main
    GIT_SHALLOW    TRUE
    # replaces the STL in scurve with ETL - std::cout alone pulled ~150 KB of iostream / locale
    PATCH_COMMAND  ${CMAKE_COMMAND} -DPATCH_HASH=${scurve_patch_hash} -P ${CMAKE_CURRENT_LIST_DIR}/patch_scurve.cmake
)

FetchContent_Declare( 
    AGUA 
    GIT_REPOSITORY  https://github.com/SourSmack/AGUA-rt.git
    GIT_TAG        main
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(InlineOS etl scurve AGUA)

add_library(etl_lib INTERFACE)
target_include_directories(etl_lib INTERFACE "${etl_SOURCE_DIR}/include")

add_library(scurve_lib STATIC
    "${scurve_SOURCE_DIR}/scurve.cpp"
)
target_include_directories(scurve_lib PUBLIC
    "${scurve_SOURCE_DIR}"
)
target_link_libraries(scurve_lib PUBLIC etl_lib)   # scurve.h includes etl/absolute.h after the patch

target_link_libraries(inlineos_esp_freertos_deps INTERFACE idf::freertos)

target_link_libraries(${COMPONENT_LIB} INTERFACE
    InlineOS::esp::freertos
    etl_lib
    scurve_lib
    AGUA::SynchEsp
    ${PLATFORM_DRIVER_TARGETS}
    idf::freertos
)
