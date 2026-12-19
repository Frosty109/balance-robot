// Wheel odometry: turns the armed row's encoder sums into a pose on the floor plane.
#pragma once

#include <cstdint>
#include <optional>

namespace balance_car::core
{

struct OdometryConfig
{
    double track_mm {0.0};              // tyre contact centre to centre; measured, so no default
    double counts_per_mm {6.27};        // the firmware's nominal scale for mean wheel travel
    std::uint32_t min_row_gap_ms {50};  // rows closer than this give no velocity
    std::uint32_t max_row_gap_ms {250}; // rows further apart than this mean rows were lost
};

// One armed row in wire units.
struct WheelSample
{
    std::int32_t left_counts {0};
    std::int32_t right_counts {0};
    std::int32_t yaw_rate_ddeg_s {0};
    std::uint32_t uptime_ms {0};
};

// x forward and y left in metres; heading counter-clockwise from x, in (-pi, pi].
struct Pose2D
{
    double x_m {0.0};
    double y_m {0.0};
    double heading_rad {0.0};
};

struct OdometryState
{
    Pose2D pose {};
    double forward_m_s {0.0};
    double yaw_rate_rad_s {0.0};
    double gyro_heading_rad {0.0};  // diagnostic: gz integrated, never used for the pose
    std::uint32_t rows {0};
    std::uint32_t gaps {0};         // rows that arrived late, so travel was probably lost
    std::uint32_t restarts {0};     // uptime went backwards: the MCU rebooted
};

// Wraps an angle into (-pi, pi].
[[nodiscard]] double wrap_angle(double angle_rad);

// A yaw rate in tenths of a degree per second, as radians per second.
[[nodiscard]] double ddeg_s_to_rad_s(std::int32_t rate_ddeg_s);

// Moves a pose by one window of wheel travel; a longer right path is a left turn.
[[nodiscard]] Pose2D advance_pose(Pose2D pose, double left_mm, double right_mm, double track_mm);

class WheelOdometry
{
public:
    // Throws std::invalid_argument unless track_mm and counts_per_mm are both above zero.
    explicit WheelOdometry(OdometryConfig config);

    void on_armed_row(const WheelSample& sample);

    // The next row has no previous row to time against; call on disarm.
    void break_sequence();

    // Pose, gyro heading and counters back to zero.
    void reset();

    [[nodiscard]] const OdometryState& state() const { return state_; }

private:
    OdometryConfig config_;
    OdometryState state_ {};
    std::optional<std::uint32_t> previous_uptime_ms_ {};
};

}  // namespace balance_car::core
