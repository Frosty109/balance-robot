#include "balance_car_core/odometry.hpp"

#include <cmath>
#include <numbers>
#include <stdexcept>

namespace balance_car::core
{

double wrap_angle(double angle_rad)
{
    constexpr double full_turn {2.0 * std::numbers::pi};
    double wrapped = std::remainder(angle_rad, full_turn);
    // std::remainder gives [-pi, pi]; the range here keeps +pi and drops -pi.
    if (wrapped <= -std::numbers::pi)
    {
        wrapped += full_turn;
    }
    return wrapped;
}

double ddeg_s_to_rad_s(std::int32_t rate_ddeg_s)
{
    constexpr double ddeg_per_deg {10.0};
    constexpr double deg_per_half_turn {180.0};
    const double rate_deg_s = rate_ddeg_s / ddeg_per_deg;
    return rate_deg_s * std::numbers::pi / deg_per_half_turn;
}

Pose2D advance_pose(Pose2D pose, double left_mm, double right_mm, double track_mm)
{
    constexpr double mm_per_m { 1000 };

    const double distance_travelled_m = (left_mm + right_mm) / 2 / mm_per_m;
    const double change_in_heading_rad = (right_mm - left_mm) / track_mm;
    const double midpoint_heading_rad = pose.heading_rad + change_in_heading_rad / 2;

    pose.x_m += distance_travelled_m * std::cos(midpoint_heading_rad);
    pose.y_m += distance_travelled_m * std::sin(midpoint_heading_rad);
    pose.heading_rad = wrap_angle(pose.heading_rad + change_in_heading_rad);
    
    return pose;
}

WheelOdometry::WheelOdometry(OdometryConfig config)
    : config_(config)
{
    if (config_.track_mm <= 0.0)
    {
        throw std::invalid_argument("odometry needs a measured track_mm above zero");
    }
    if (config_.counts_per_mm <= 0.0)
    {
        throw std::invalid_argument("odometry needs counts_per_mm above zero");
    }
}

void WheelOdometry::on_armed_row(const WheelSample& sample)
{
    constexpr double mm_per_m { 1000 };
    constexpr double ms_per_s { 1000 };

    ++state_.rows;

    const double left_mm = sample.left_counts / config_.counts_per_mm;
    const double right_mm = sample.right_counts / config_.counts_per_mm;
    const Pose2D pose_before { state_.pose };
    state_.pose = advance_pose(pose_before, left_mm, right_mm, config_.track_mm);

    state_.forward_m_s = 0.0;
    state_.yaw_rate_rad_s = 0.0;

    bool has_previous = previous_uptime_ms_.has_value();
    if (has_previous && sample.uptime_ms < *previous_uptime_ms_)
    {
        ++state_.restarts;
        has_previous = false;
        
    }
    
    if (has_previous)
    {
        const std::uint32_t elapsed_time = sample.uptime_ms - *previous_uptime_ms_;

        if (elapsed_time > config_.max_row_gap_ms)
        {
            ++state_.gaps;
        }
        else if (elapsed_time >= config_.min_row_gap_ms)
        {
            const double elapsed_s = elapsed_time / ms_per_s;
            const double distance_m = (left_mm + right_mm) / 2.0 / mm_per_m;
            const double heading_change_rad = wrap_angle(state_.pose.heading_rad - pose_before.heading_rad);

            state_.forward_m_s = distance_m / elapsed_s;
            state_.yaw_rate_rad_s = heading_change_rad / elapsed_s;

            const double gyro_change_rad = ddeg_s_to_rad_s(sample.yaw_rate_ddeg_s) * elapsed_s;
            state_.gyro_heading_rad  = wrap_angle(state_.gyro_heading_rad + gyro_change_rad);
        }
    }

    previous_uptime_ms_ = sample.uptime_ms;
}

void WheelOdometry::break_sequence()
{
    previous_uptime_ms_.reset();
}

void WheelOdometry::reset()
{
    state_ = OdometryState {};
    previous_uptime_ms_.reset();
}

}  // namespace balance_car::core
