// Decides the target the bridge sends each period: the latest command, only while fresh and armed.
#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string_view>

namespace balance_car::core
{

// Wire units, as encode_motion() takes them.
struct MotionTarget
{
    std::int32_t forward_mm_s {0};
    std::int32_t yaw_tenths_dps {0};
};

struct GateLimits
{
    std::int32_t max_forward_mm_s {50};
    std::int32_t max_yaw_tenths_dps {100};           // 10 deg/s
    std::chrono::milliseconds max_command_age {200};
};

class CommandGate
{
public:
    using Clock = std::chrono::steady_clock;

    explicit CommandGate(GateLimits limits);

    // ROS units: m/s forward, rad/s yaw, counter-clockwise positive. Ignored unless armed.
    void on_command(double linear_x_m_s, double angular_z_rad_s, Clock::time_point now);

    // One line from the car: ARMED allows motion; a disarming line clears it and the command.
    void on_car_line(std::string_view line);

    // Zero unless armed and the latest command is no older than max_command_age.
    [[nodiscard]] MotionTarget target(Clock::time_point now) const;

    [[nodiscard]] bool armed() const { return armed_; }

private:
    struct TimedTarget
    {
        MotionTarget target;
        Clock::time_point received;
    };

    GateLimits limits_;
    bool armed_ {false};
    std::optional<TimedTarget> latest_;
};

}  // namespace balance_car::core
