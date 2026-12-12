cmake_minimum_required(VERSION 3.20)
project(balance_car_proximity LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(ament_cmake REQUIRED)
find_package(balance_car_core REQUIRED)
find_package(balance_car_interfaces REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)

add_library(range_conversion STATIC src/range_conversion.cpp)
target_include_directories(range_conversion PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_compile_options(range_conversion PRIVATE -Wall -Wextra)
target_link_libraries(range_conversion PUBLIC
  balance_car_core::balance_car_core
  ${balance_car_interfaces_TARGETS})

add_executable(proximity_stop src/proximity_node.cpp)
# A missed enum case in the name tables must fail the build, not slip through as a warning.
target_compile_options(proximity_stop PRIVATE -Wall -Wextra -Werror=switch)
target_link_libraries(proximity_stop
  range_conversion
  rclcpp::rclcpp
  ${geometry_msgs_TARGETS}
  ${std_msgs_TARGETS}
  ${std_srvs_TARGETS})
install(TARGETS proximity_stop DESTINATION lib/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  ament_add_gtest(test_range_conversion test/test_range_conversion.cpp)
  target_link_libraries(test_range_conversion range_conversion)
endif()

ament_package()
