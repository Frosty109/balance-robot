#include "balance_car_core/command_gate.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace balance_car::core
{
namespace
{

// Lines after which the firmware is not armed, or may not be.
constexpr std::array<std::string_view, 5> disarming_lines {
    "DISARMED", "FAULT", "STALE", "BOOT", "LINK DISARM",
};

std::int32_t to_bounded_int(double value, std::int32_t limit)
{
    if (!std::isfinite(value))
    {
        return 0;
    }
    const double bound = static_cast<double>(limit);
    const double clamped = std::clamp(value, -bound, bound);
    return static_cast<std::int32_t>(std::lround(clamped));
}

}  // namespace

CommandGate::CommandGate(GateLimits limits)
    : limits_(limits)
{
}

void CommandGate::on_command(double linear_x_m_s, double angular_z_rad_s, Clock::time_point now)
{
    // Arming must start from rest, so a command sent before ARMED is never replayed.
    if (!armed_)
    {
        return;
    }
    const double forward_mm_s = linear_x_m_s * 1000.0;
    const double yaw_tenths_dps = angular_z_rad_s * 180.0 / std::numbers::pi * 10.0;

    MotionTarget target;
    target.forward_mm_s = to_bounded_int(forward_mm_s, limits_.max_forward_mm_s);
    target.yaw_tenths_dps = to_bounded_int(yaw_tenths_dps, limits_.max_yaw_tenths_dps);
    latest_ = TimedTarget {target, now};
}

void CommandGate::on_car_line(std::string_view line)
{
    if (line.starts_with("ARMED "))
    {
        armed_ = true;
        return;
    }
    for (const std::string_view prefix : disarming_lines)
    {
        if (line.starts_with(prefix))
        {
            armed_ = false;
            latest_.reset();
            return;
        }
    }
}

MotionTarget CommandGate::target(Clock::time_point now) const
{
    if (!armed_ || !latest_)
    {
        return {};
    }
    const auto age = now - latest_->received;
    if (age > limits_.max_command_age)
    {
        return {};
    }
    return latest_->target;
}

}  // namespace balance_car::core
