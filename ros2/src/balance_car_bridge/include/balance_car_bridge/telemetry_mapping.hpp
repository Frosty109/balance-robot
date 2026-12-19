// Converts a parsed armed health row into the ROS ArmedTelemetry message.
#pragma once

#include <optional>

#include <balance_car_core/health_telemetry.hpp>
#include <balance_car_interfaces/msg/armed_telemetry.hpp>
#include <builtin_interfaces/msg/time.hpp>

namespace balance_car::bridge
{

// An armed row as a message in frame base_link; a disarmed row gives nothing.
[[nodiscard]] std::optional<balance_car_interfaces::msg::ArmedTelemetry> armed_telemetry_message(
    const core::HealthTelemetry& row,
    const builtin_interfaces::msg::Time& receipt_stamp);

}  // namespace balance_car::bridge
