// The conversions the odometry node uses between ROS messages and the core.
#include "balance_car_odometry/odometry_conversion.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

using balance_car::core::OdometryState;
using balance_car::core::WheelSample;
using balance_car::odometry::odometry_message;
using balance_car::odometry::quaternion_from_heading;
using balance_car::odometry::sample_from_msg;
using balance_car::odometry::transform_message;
using geometry_msgs::msg::Quaternion;
using TelemetryMsg = balance_car_interfaces::msg::ArmedTelemetry;

namespace
{

constexpr double tolerance {1e-12};
constexpr double quarter_turn {std::numbers::pi / 2.0};
const double half_root_two {std::sqrt(0.5)};

}  // namespace

TEST(SampleFromMsgTest, CopiesTheFourOdometryFields)
{
    TelemetryMsg msg;
    msg.left_encoder_counts = 31;
    msg.right_encoder_counts = -29;
    msg.yaw_rate_ddeg_s = -12;
    msg.uptime_ms = 123456;
    msg.velocity_integral = -1304;

    const WheelSample sample = sample_from_msg(msg);
    EXPECT_EQ(sample.left_counts, 31);
    EXPECT_EQ(sample.right_counts, -29);
    EXPECT_EQ(sample.yaw_rate_ddeg_s, -12);
    EXPECT_EQ(sample.uptime_ms, 123456u);
}

TEST(QuaternionFromHeadingTest, ZeroHeadingIsNoRotation)
{
    const Quaternion rotation = quaternion_from_heading(0.0);
    EXPECT_NEAR(rotation.x, 0.0, tolerance);
    EXPECT_NEAR(rotation.y, 0.0, tolerance);
    EXPECT_NEAR(rotation.z, 0.0, tolerance);
    EXPECT_NEAR(rotation.w, 1.0, tolerance);
}

TEST(QuaternionFromHeadingTest, QuarterTurnLeft)
{
    const Quaternion rotation = quaternion_from_heading(quarter_turn);
    EXPECT_NEAR(rotation.z, half_root_two, tolerance);
    EXPECT_NEAR(rotation.w, half_root_two, tolerance);
}

TEST(QuaternionFromHeadingTest, QuarterTurnRightHasNegativeZ)
{
    const Quaternion rotation = quaternion_from_heading(-quarter_turn);
    EXPECT_NEAR(rotation.z, -half_root_two, tolerance);
    EXPECT_NEAR(rotation.w, half_root_two, tolerance);
}

TEST(QuaternionFromHeadingTest, HalfTurn)
{
    const Quaternion rotation = quaternion_from_heading(std::numbers::pi);
    EXPECT_NEAR(rotation.z, 1.0, tolerance);
    EXPECT_NEAR(rotation.w, 0.0, tolerance);
}

TEST(QuaternionFromHeadingTest, StaysAboutTheVerticalAxisAtUnitLength)
{
    constexpr double step_rad {0.1};
    for (double heading = -3.1; heading <= 3.1; heading += step_rad)
    {
        const Quaternion rotation = quaternion_from_heading(heading);
        const double length_squared = rotation.z * rotation.z + rotation.w * rotation.w;
        EXPECT_NEAR(rotation.x, 0.0, tolerance) << "heading " << heading;
        EXPECT_NEAR(rotation.y, 0.0, tolerance) << "heading " << heading;
        EXPECT_NEAR(length_squared, 1.0, tolerance) << "heading " << heading;
    }
}

TEST(QuaternionFromHeadingTest, HeadingCanBeReadBack)
{
    constexpr double heading {-2.5};
    const Quaternion rotation = quaternion_from_heading(heading);
    const double read_back = 2.0 * std::atan2(rotation.z, rotation.w);
    EXPECT_NEAR(read_back, heading, tolerance);
}

TEST(OdometryMessageTest, CarriesPoseVelocityFramesAndStamp)
{
    OdometryState state;
    state.pose.x_m = 1.25;
    state.pose.y_m = -0.5;
    state.pose.heading_rad = 0.75;
    state.forward_m_s = 0.05;
    state.yaw_rate_rad_s = -0.2;
    builtin_interfaces::msg::Time stamp;
    stamp.sec = 1700000000;
    stamp.nanosec = 250000000;

    const nav_msgs::msg::Odometry odometry = odometry_message(state, stamp);
    EXPECT_EQ(odometry.header.stamp, stamp);
    EXPECT_EQ(odometry.header.frame_id, "odom");
    EXPECT_EQ(odometry.child_frame_id, "base_link");
    EXPECT_DOUBLE_EQ(odometry.pose.pose.position.x, 1.25);
    EXPECT_DOUBLE_EQ(odometry.pose.pose.position.y, -0.5);
    EXPECT_DOUBLE_EQ(odometry.pose.pose.position.z, 0.0);
    EXPECT_EQ(odometry.pose.pose.orientation, quaternion_from_heading(0.75));
    EXPECT_DOUBLE_EQ(odometry.twist.twist.linear.x, 0.05);
    EXPECT_DOUBLE_EQ(odometry.twist.twist.linear.y, 0.0);
    EXPECT_DOUBLE_EQ(odometry.twist.twist.angular.z, -0.2);
}

TEST(OdometryMessageTest, EstimatedAxesHaveAVariance)
{
    const builtin_interfaces::msg::Time stamp;
    const nav_msgs::msg::Odometry odometry = odometry_message(OdometryState {}, stamp);
    constexpr std::size_t x {0};
    constexpr std::size_t y {7};
    constexpr std::size_t yaw {35};
    EXPECT_GT(odometry.pose.covariance[x], 0.0);
    EXPECT_GT(odometry.pose.covariance[y], 0.0);
    EXPECT_GT(odometry.pose.covariance[yaw], 0.0);
    EXPECT_GT(odometry.twist.covariance[x], 0.0);
    EXPECT_GT(odometry.twist.covariance[yaw], 0.0);
}

TEST(TransformMessageTest, MatchesTheOdometryPose)
{
    OdometryState state;
    state.pose.x_m = 0.3;
    state.pose.y_m = 0.4;
    state.pose.heading_rad = 1.0;
    builtin_interfaces::msg::Time stamp;
    stamp.sec = 12;
    const nav_msgs::msg::Odometry odometry = odometry_message(state, stamp);

    const geometry_msgs::msg::TransformStamped transform = transform_message(odometry);
    EXPECT_EQ(transform.header.stamp, stamp);
    EXPECT_EQ(transform.header.frame_id, "odom");
    EXPECT_EQ(transform.child_frame_id, "base_link");
    EXPECT_DOUBLE_EQ(transform.transform.translation.x, 0.3);
    EXPECT_DOUBLE_EQ(transform.transform.translation.y, 0.4);
    EXPECT_EQ(transform.transform.rotation, odometry.pose.pose.orientation);
}
