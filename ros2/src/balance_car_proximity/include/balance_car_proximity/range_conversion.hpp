// Converts the ROS RangeReading message back into the core's RangeReading.
#pragma once

#include <balance_car_core/telemetry.hpp>
#include <balance_car_interfaces/msg/range_reading.hpp>

namespace balance_car::proximity
{

// An unknown status code becomes an invalid status, never valid.
[[nodiscard]] core::RangeReading from_msg(const balance_car_interfaces::msg::RangeReading& msg);

}  // namespace balance_car::proximity
