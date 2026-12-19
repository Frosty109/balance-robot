// Conversions between the ROS messages and the core's odometry types.
#pragma once

#include <balance_car_core/odometry.hpp>
#include <balance_car_interfaces/msg/armed_telemetry.hpp>
#include <builtin_interfaces/msg/time.hpp>
#include <geometry_msgs/msg/quaternion.hpp>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <nav_msgs/msg/odometry.hpp>

namespace balance_car::odometry
{

inline constexpr const char* odom_frame {"odom"};
inline constexpr const char* base_frame {"base_link"};

// The four fields of an armed row that odometry uses, still in wire units.
[[nodiscard]] core::WheelSample sample_from_msg(
    const balance_car_interfaces::msg::ArmedTelemetry& msg);

// A rotation about the vertical axis by heading_rad, counter-clockwise positive.
[[nodiscard]] geometry_msgs::msg::Quaternion quaternion_from_heading(double heading_rad);

// Pose in the odom frame and velocity in the base_link frame, stamped as given.
[[nodiscard]] nav_msgs::msg::Odometry odometry_message(
    const core::OdometryState& state, const builtin_interfaces::msg::Time& stamp);

// The same pose as an odom -> base_link transform.
[[nodiscard]] geometry_msgs::msg::TransformStamped transform_message(
    const nav_msgs::msg::Odometry& odometry);

}  // namespace balance_car::odometry
