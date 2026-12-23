cmake_minimum_required(VERSION 3.22)
set(EXTRA_COMPONENT_DIRS "../components" "mocks")

set(COMPONENTS
    esp_linux_stubs
    
    external
    dto
    model
    interfaces
    logic
    dal
    main
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(tests)
