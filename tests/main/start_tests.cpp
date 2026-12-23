#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <cstdio>
#include <unistd.h>


extern "C" void app_main(){

    printf("Running the unit tests on Linux...\n");
    
    /* Starts GMock/GTest with artificial argc/argv. */
    int argc = 1;
    char* argv[] = {(char*)"test_runner", nullptr};
    ::testing::InitGoogleMock(&argc, argv);
    
    /* Runs all tests. */
    int result = RUN_ALL_TESTS();
    
    /* Ends the program and returns the result to the terminal ( Linux target ).
     * _exit instead of exit: the order in which static objects of different files are destroyed is
     * unspecified, and the global mocks ( inline in mocks.hpp ) must not outlive the registry of gmock.
     * TearDown of every fixture has already verified the expectations, so no destructor is needed. */
    fflush(stdout);
    fflush(stderr);
    _exit(result);

}