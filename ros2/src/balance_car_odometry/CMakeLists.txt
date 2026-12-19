cmake_minimum_required(VERSION 3.20)
project(balance_car_odometry LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(ament_cmake REQUIRED)
find_package(balance_car_core REQUIRED)
find_package(balance_car_interfaces REQUIRED)
find_package(builtin_interfaces REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(tf2_ros REQUIRED)

add_library(odometry_conversion STATIC src/odometry_conversion.cpp)
target_include_directories(odometry_conversion PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_compile_options(odometry_conversion PRIVATE -Wall -Wextra)
target_link_libraries(odometry_conversion PUBLIC
  balance_car_core::balance_car_core
  ${balance_car_interfaces_TARGETS}
  ${builtin_interfaces_TARGETS}
  ${geometry_msgs_TARGETS}
  ${nav_msgs_TARGETS})

add_executable(wheel_odometry src/odometry_node.cpp)
target_compile_options(wheel_odometry PRIVATE -Wall -Wextra)
target_link_libraries(wheel_odometry
  odometry_conversion
  rclcpp::rclcpp
  tf2_ros::tf2_ros
  ${std_msgs_TARGETS}
  ${std_srvs_TARGETS})
install(TARGETS wheel_odometry DESTINATION lib/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  ament_add_gtest(test_odometry_conversion test/test_odometry_conversion.cpp)
  target_link_libraries(test_odometry_conversion odometry_conversion)
endif()

ament_package()
