#include "balance_car_bridge/telemetry_mapping.hpp"

#include <string_view>

#include <gtest/gtest.h>

using balance_car::bridge::armed_telemetry_message;
using balance_car::core::parse_health;

// The node's whole path for one armed row: wire text in, message with the receipt stamp out.
TEST(TelemetryMapping, ArmedRowBecomesMessage)
{
    builtin_interfaces::msg::Time stamp;
    stamp.sec = 7;
    stamp.nanosec = 9;
    const std::string_view line {
        "angle=-234 bal=120 i=-1000 tr=30 vx=-50 wz=-300 gz=125 "
        "L=-1500 R=1600 enc_l=-12 enc_r=13 t=123556 poll=4"};
    const auto row = parse_health(line);
    ASSERT_TRUE(row.has_value());

    const auto msg = armed_telemetry_message(*row, stamp);

    ASSERT_TRUE(msg.has_value());
    EXPECT_EQ(msg->header.stamp, stamp);
    EXPECT_EQ(msg->header.frame_id, "base_link");
    EXPECT_EQ(msg->uptime_ms, 123556u);
    EXPECT_EQ(msg->angle_cdeg, -234);
    EXPECT_EQ(msg->yaw_rate_ddeg_s, 125);
    EXPECT_EQ(msg->target_velocity_mm_s, -50);
    EXPECT_EQ(msg->target_yaw_rate_ddeg_s, -300);
    EXPECT_EQ(msg->balance_effort, 120);
    EXPECT_EQ(msg->velocity_integral, -1000);
    EXPECT_EQ(msg->turn_effort, 30);
    EXPECT_EQ(msg->left_effort, -1500);
    EXPECT_EQ(msg->right_effort, 1600);
    EXPECT_EQ(msg->left_encoder_counts, -12);
    EXPECT_EQ(msg->right_encoder_counts, 13);
    EXPECT_EQ(msg->max_poll_ms, 4u);
}

// A disarmed row has no encoder fields, so it must not appear as armed telemetry.
TEST(TelemetryMapping, DisarmedRowGivesNothing)
{
    const std::string_view line {
        "state=DISARMED angle=-123 gz=25 battery=750 t=123456 poll=4 dtmax=11"};
    const auto row = parse_health(line);
    ASSERT_TRUE(row.has_value());

    const auto msg = armed_telemetry_message(*row, builtin_interfaces::msg::Time {});

    EXPECT_FALSE(msg.has_value());
}
