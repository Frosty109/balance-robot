#include "balance_car_bridge/telemetry_mapping.hpp"

#include <variant>

namespace balance_car::bridge
{

using Msg = balance_car_interfaces::msg::ArmedTelemetry;

std::optional<Msg> armed_telemetry_message(
    const core::HealthTelemetry& row,
    const builtin_interfaces::msg::Time& receipt_stamp)
{
    const auto* armed = std::get_if<core::ArmedHealth>(&row.details);
    if (armed == nullptr)
    {
        return std::nullopt;
    }

    Msg msg;
    msg.header.stamp = receipt_stamp;
    msg.header.frame_id = "base_link";
    msg.uptime_ms = row.uptime_ms;
    msg.angle_cdeg = row.angle_cdeg;
    msg.yaw_rate_ddeg_s = row.yaw_rate_ddeg_s;
    msg.target_velocity_mm_s = armed->target_velocity_mm_s;
    msg.target_yaw_rate_ddeg_s = armed->target_yaw_rate_ddeg_s;
    msg.balance_effort = armed->balance_effort;
    msg.velocity_integral = armed->velocity_integral;
    msg.turn_effort = armed->turn_effort;
    msg.left_effort = armed->left_effort;
    msg.right_effort = armed->right_effort;
    msg.left_encoder_counts = armed->left_encoder_counts;
    msg.right_encoder_counts = armed->right_encoder_counts;
    msg.max_poll_ms = row.max_poll_ms;
    return msg;
}

}  // namespace balance_car::bridge
