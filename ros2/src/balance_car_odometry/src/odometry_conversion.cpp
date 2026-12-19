#include "balance_car_odometry/odometry_conversion.hpp"

#include <cmath>
#include <cstddef>

namespace balance_car::odometry
{
namespace
{

// Diagonal entries of a row-major 6x6 covariance over x, y, z, roll, pitch, yaw.
constexpr std::size_t covariance_x {0};
constexpr std::size_t covariance_y {7};
constexpr std::size_t covariance_yaw {35};

// Placeholders, deliberately large (1 m2, 1 rad2); the validation runs replace them.
constexpr double unmeasured_position_variance {1.0};
constexpr double unmeasured_heading_variance {1.0};
constexpr double unmeasured_speed_variance {1.0};
constexpr double unmeasured_yaw_rate_variance {1.0};

}  // namespace

core::WheelSample sample_from_msg(const balance_car_interfaces::msg::ArmedTelemetry& msg)
{
    core::WheelSample sample;
    sample.left_counts = msg.left_encoder_counts;
    sample.right_counts = msg.right_encoder_counts;
    sample.yaw_rate_ddeg_s = msg.yaw_rate_ddeg_s;
    sample.uptime_ms = msg.uptime_ms;
    return sample;
}

geometry_msgs::msg::Quaternion quaternion_from_heading(double heading_rad)
{
    const double half_angle_rad {heading_rad / 2.0};
    geometry_msgs::msg::Quaternion rotation;
    rotation.z = std::sin(half_angle_rad);
    rotation.w = std::cos(half_angle_rad);
    return rotation;
}

nav_msgs::msg::Odometry odometry_message(
    const core::OdometryState& state, const builtin_interfaces::msg::Time& stamp)
{
    nav_msgs::msg::Odometry odometry;
    odometry.header.stamp = stamp;
    odometry.header.frame_id = odom_frame;
    odometry.child_frame_id = base_frame;

    odometry.pose.pose.position.x = state.pose.x_m;
    odometry.pose.pose.position.y = state.pose.y_m;
    odometry.pose.pose.orientation = quaternion_from_heading(state.pose.heading_rad);
    odometry.pose.covariance[covariance_x] = unmeasured_position_variance;
    odometry.pose.covariance[covariance_y] = unmeasured_position_variance;
    odometry.pose.covariance[covariance_yaw] = unmeasured_heading_variance;

    // The car cannot move sideways, so the velocity is forward speed and yaw rate only.
    odometry.twist.twist.linear.x = state.forward_m_s;
    odometry.twist.twist.angular.z = state.yaw_rate_rad_s;
    odometry.twist.covariance[covariance_x] = unmeasured_speed_variance;
    odometry.twist.covariance[covariance_yaw] = unmeasured_yaw_rate_variance;
    return odometry;
}

geometry_msgs::msg::TransformStamped transform_message(const nav_msgs::msg::Odometry& odometry)
{
    geometry_msgs::msg::TransformStamped transform;
    transform.header = odometry.header;
    transform.child_frame_id = odometry.child_frame_id;
    transform.transform.translation.x = odometry.pose.pose.position.x;
    transform.transform.translation.y = odometry.pose.pose.position.y;
    transform.transform.translation.z = odometry.pose.pose.position.z;
    transform.transform.rotation = odometry.pose.pose.orientation;
    return transform;
}

}  // namespace balance_car::odometry
