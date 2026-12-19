cmake_minimum_required(VERSION 3.20)
project(balance_car_core VERSION 0.1.0 LANGUAGES CXX)

add_library(balance_car_core
    src/telemetry.cpp
    src/state_events.cpp
    src/health_telemetry.cpp
    src/protocol.cpp
    src/command_gate.cpp
    src/proximity_policy.cpp
    src/odometry.cpp
)
add_library(balance_car_core::balance_car_core ALIAS balance_car_core)

target_compile_features(balance_car_core PUBLIC cxx_std_23)
target_include_directories(balance_car_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_options(balance_car_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

option(BALANCE_CAR_CORE_BUILD_TESTS "Build the core unit tests" ON)
if(BALANCE_CAR_CORE_BUILD_TESTS)
    enable_testing()
    # The host build supplies GoogleTest via FetchContent; colcon on the Q6A finds the system package.
    if(NOT TARGET GTest::gtest_main)
        find_package(GTest REQUIRED)
    endif()

    add_executable(balance_car_core_tests
        test/test_telemetry.cpp
        test/test_line_buffer.cpp
        test/test_state_events.cpp
        test/test_health_telemetry.cpp
        test/test_protocol.cpp
        test/test_command_gate.cpp
        test/test_proximity_policy.cpp
        test/test_odometry.cpp
    )
    target_link_libraries(balance_car_core_tests PRIVATE
        balance_car_core::balance_car_core
        GTest::gtest_main
    )

    include(GoogleTest)
    gtest_discover_tests(balance_car_core_tests DISCOVERY_MODE PRE_TEST)
endif()

install(TARGETS balance_car_core
    EXPORT balance_car_coreTargets
    ARCHIVE DESTINATION lib
)

install(DIRECTORY include/ DESTINATION include)

install(EXPORT balance_car_coreTargets
    FILE balance_car_coreConfig.cmake
    NAMESPACE balance_car_core::
    DESTINATION lib/cmake/balance_car_core
)
