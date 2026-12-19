#include "balance_car_core/odometry.hpp"

#include <cmath>
#include <cstdint>
#include <numbers>
#include <stdexcept>

#include <gtest/gtest.h>

using namespace balance_car::core;

namespace
{

constexpr double pi {std::numbers::pi};
constexpr double track_mm {160.0};      // a round test value, not the car's measured track
constexpr double counts_per_mm {10.0};  // a round test value: 10 counts is 1 mm
constexpr double tiny {1e-9};

constexpr OdometryConfig test_config {
    .track_mm = track_mm,
    .counts_per_mm = counts_per_mm,
    .min_row_gap_ms = 50,
    .max_row_gap_ms = 250,
};

WheelSample row(std::int32_t left_counts, std::int32_t right_counts, std::uint32_t uptime_ms)
{
    WheelSample sample;
    sample.left_counts = left_counts;
    sample.right_counts = right_counts;
    sample.uptime_ms = uptime_ms;
    return sample;
}

// Wheel travel that turns the car on the spot by the given angle; left is positive.
double spin_travel_mm(double angle_rad)
{
    return angle_rad * track_mm / 2.0;
}

}  // namespace

TEST(WrapAngle, KeepsPlusPiAndDropsMinusPi)
{
    EXPECT_NEAR(wrap_angle(0.5), 0.5, tiny);
    EXPECT_NEAR(wrap_angle(pi + 0.25), -pi + 0.25, tiny);
    EXPECT_NEAR(wrap_angle(-pi - 0.25), pi - 0.25, tiny);
    EXPECT_NEAR(wrap_angle(pi), pi, tiny);
    EXPECT_NEAR(wrap_angle(-pi), pi, tiny);
    EXPECT_NEAR(wrap_angle(5.0 * pi / 2.0), pi / 2.0, tiny);
}

TEST(AdvancePose, StraightForwardMovesAlongX)
{
    const Pose2D pose = advance_pose(Pose2D {}, 300.0, 300.0, track_mm);

    EXPECT_NEAR(pose.x_m, 0.3, tiny);
    EXPECT_NEAR(pose.y_m, 0.0, tiny);
    EXPECT_NEAR(pose.heading_rad, 0.0, tiny);
}

TEST(AdvancePose, StraightBackwardMovesAlongMinusX)
{
    const Pose2D pose = advance_pose(Pose2D {}, -200.0, -200.0, track_mm);

    EXPECT_NEAR(pose.x_m, -0.2, tiny);
    EXPECT_NEAR(pose.y_m, 0.0, tiny);
    EXPECT_NEAR(pose.heading_rad, 0.0, tiny);
}

// Forward travel must follow the heading the car already has, not the x axis.
TEST(AdvancePose, StraightTravelFollowsTheHeading)
{
    Pose2D facing_left;
    facing_left.heading_rad = pi / 2.0;

    const Pose2D pose = advance_pose(facing_left, 100.0, 100.0, track_mm);

    EXPECT_NEAR(pose.x_m, 0.0, tiny);
    EXPECT_NEAR(pose.y_m, 0.1, tiny);
    EXPECT_NEAR(pose.heading_rad, pi / 2.0, tiny);
}

TEST(AdvancePose, RightWheelFurtherTurnsLeftOnTheSpot)
{
    const double travel_mm = spin_travel_mm(pi / 2.0);

    const Pose2D pose = advance_pose(Pose2D {}, -travel_mm, travel_mm, track_mm);

    EXPECT_NEAR(pose.x_m, 0.0, tiny);
    EXPECT_NEAR(pose.y_m, 0.0, tiny);
    EXPECT_NEAR(pose.heading_rad, pi / 2.0, tiny);
}

TEST(AdvancePose, LeftWheelFurtherTurnsRightOnTheSpot)
{
    const double travel_mm = spin_travel_mm(pi / 2.0);

    const Pose2D pose = advance_pose(Pose2D {}, travel_mm, -travel_mm, track_mm);

    EXPECT_NEAR(pose.x_m, 0.0, tiny);
    EXPECT_NEAR(pose.y_m, 0.0, tiny);
    EXPECT_NEAR(pose.heading_rad, -pi / 2.0, tiny);
}

TEST(AdvancePose, HeadingWrapsAcrossPiBothWays)
{
    const double quarter_turn_mm = spin_travel_mm(pi / 2.0);
    Pose2D nearly_behind_left;
    nearly_behind_left.heading_rad = 3.0 * pi / 4.0;
    Pose2D nearly_behind_right;
    nearly_behind_right.heading_rad = -3.0 * pi / 4.0;

    const Pose2D turned_left =
        advance_pose(nearly_behind_left, -quarter_turn_mm, quarter_turn_mm, track_mm);
    const Pose2D turned_right =
        advance_pose(nearly_behind_right, quarter_turn_mm, -quarter_turn_mm, track_mm);

    EXPECT_NEAR(turned_left.heading_rad, -3.0 * pi / 4.0, tiny);
    EXPECT_NEAR(turned_right.heading_rad, 3.0 * pi / 4.0, tiny);
}

// The move uses the heading halfway through the turn, so one step of a turn lands off the x axis.
TEST(AdvancePose, MovesAlongTheHeadingHalfwayThroughTheTurn)
{
    // Left 20 mm and right 180 mm: 100 mm of travel and a heading change of 160 / 160 = 1 rad.
    const Pose2D pose = advance_pose(Pose2D {}, 20.0, 180.0, track_mm);

    EXPECT_NEAR(pose.x_m, 0.1 * std::cos(0.5), tiny);
    EXPECT_NEAR(pose.y_m, 0.1 * std::sin(0.5), tiny);
    EXPECT_NEAR(pose.heading_rad, 1.0, tiny);
}

TEST(AdvancePose, QuarterCircleToTheLeft)
{
    // Yours to write: see the walkthrough.
    GTEST_SKIP() << "left for the operator";
}

TEST(WheelOdometry, RejectsAMissingTrackOrScale)
{
    OdometryConfig no_track = test_config;
    no_track.track_mm = 0.0;
    OdometryConfig no_scale = test_config;
    no_scale.counts_per_mm = 0.0;

    EXPECT_THROW(WheelOdometry {no_track}, std::invalid_argument);
    EXPECT_THROW(WheelOdometry {no_scale}, std::invalid_argument);
    EXPECT_THROW(WheelOdometry {OdometryConfig {}}, std::invalid_argument);
}

TEST(WheelOdometry, FirstRowMovesThePoseButReportsNoVelocity)
{
    WheelOdometry odometry {test_config};

    odometry.on_armed_row(row(500, 500, 1000));

    const OdometryState& state = odometry.state();
    EXPECT_EQ(state.rows, 1u);
    EXPECT_NEAR(state.pose.x_m, 0.05, tiny);
    EXPECT_NEAR(state.forward_m_s, 0.0, tiny);
    EXPECT_NEAR(state.yaw_rate_rad_s, 0.0, tiny);
    EXPECT_EQ(state.gaps, 0u);
    EXPECT_EQ(state.restarts, 0u);
}

TEST(WheelOdometry, SecondRowReportsSpeedOverTheMcuInterval)
{
    WheelOdometry odometry {test_config};
    odometry.on_armed_row(row(0, 0, 1000));

    // 50 counts is 5 mm, over 100 ms: 0.05 m/s.
    odometry.on_armed_row(row(50, 50, 1100));

    const OdometryState& state = odometry.state();
    EXPECT_NEAR(state.pose.x_m, 0.005, tiny);
    EXPECT_NEAR(state.forward_m_s, 0.05, tiny);
    EXPECT_NEAR(state.yaw_rate_rad_s, 0.0, tiny);
}

TEST(WheelOdometry, TurningRowReportsYawRate)
{
    WheelOdometry odometry {test_config};
    odometry.on_armed_row(row(0, 0, 1000));

    // Left -8 mm and right +8 mm: 16 / 160 = 0.1 rad to the left, over 100 ms.
    odometry.on_armed_row(row(-80, 80, 1100));

    const OdometryState& state = odometry.state();
    EXPECT_NEAR(state.pose.heading_rad, 0.1, tiny);
    EXPECT_NEAR(state.yaw_rate_rad_s, 1.0, tiny);
    EXPECT_NEAR(state.forward_m_s, 0.0, tiny);
}

TEST(WheelOdometry, ZeroCountRowOnlyCountsTheRow)
{
    WheelOdometry odometry {test_config};
    odometry.on_armed_row(row(0, 0, 1000));

    odometry.on_armed_row(row(0, 0, 1100));

    const OdometryState& state = odometry.state();
    EXPECT_EQ(state.rows, 2u);
    EXPECT_NEAR(state.pose.x_m, 0.0, tiny);
    EXPECT_NEAR(state.pose.y_m, 0.0, tiny);
    EXPECT_NEAR(state.pose.heading_rad, 0.0, tiny);
    EXPECT_NEAR(state.forward_m_s, 0.0, tiny);
}

// A late row means rows were lost: its own counts are still real travel, its speed is unknown.
TEST(WheelOdometry, LateRowCountsAGapAndStillMovesThePose)
{
    WheelOdometry odometry {test_config};
    odometry.on_armed_row(row(0, 0, 1000));

    odometry.on_armed_row(row(50, 50, 1400));

    const OdometryState& state = odometry.state();
    EXPECT_EQ(state.gaps, 1u);
    EXPECT_NEAR(state.pose.x_m, 0.005, tiny);
    EXPECT_NEAR(state.forward_m_s, 0.0, tiny);
}

TEST(WheelOdometry, RowAtTheGapLimitIsNotAGap)
{
    WheelOdometry odometry {test_config};
    odometry.on_armed_row(row(0, 0, 1000));

    odometry.on_armed_row(row(50, 50, 1250));

    const OdometryState& state = odometry.state();
    EXPECT_EQ(state.gaps, 0u);
    EXPECT_NEAR(state.forward_m_s, 0.02, tiny);
}

TEST(WheelOdometry, RowTooSoonAfterTheLastReportsNoVelocity)
{
    WheelOdometry odometry {test_config};
    odometry.on_armed_row(row(0, 0, 1000));

    odometry.on_armed_row(row(50, 50, 1010));

    const OdometryState& state = odometry.state();
    EXPECT_EQ(state.gaps, 0u);
    EXPECT_NEAR(state.pose.x_m, 0.005, tiny);
    EXPECT_NEAR(state.forward_m_s, 0.0, tiny);
}

TEST(WheelOdometry, VelocityIsClearedWhenTheNextRowHasNone)
{
    WheelOdometry odometry {test_config};
    odometry.on_armed_row(row(0, 0, 1000));
    odometry.on_armed_row(row(50, 50, 1100));
    ASSERT_NEAR(odometry.state().forward_m_s, 0.05, tiny);

    odometry.on_armed_row(row(50, 50, 1500));

    EXPECT_NEAR(odometry.state().forward_m_s, 0.0, tiny);
}

TEST(WheelOdometry, UptimeGoingBackwardsCountsARestartNotAGap)
{
    WheelOdometry odometry {test_config};
    odometry.on_armed_row(row(0, 0, 90000));

    odometry.on_armed_row(row(50, 50, 300));
    odometry.on_armed_row(row(50, 50, 400));

    const OdometryState& state = odometry.state();
    EXPECT_EQ(state.restarts, 1u);
    EXPECT_EQ(state.gaps, 0u);
    EXPECT_NEAR(state.pose.x_m, 0.01, tiny);
    // The row after the restart has a previous row again, so it reports a speed.
    EXPECT_NEAR(state.forward_m_s, 0.05, tiny);
}

// The same uptime twice is a row that came too soon, not a clock that went backwards.
TEST(WheelOdometry, RepeatedUptimeIsNotARestart)
{
    WheelOdometry odometry {test_config};
    odometry.on_armed_row(row(0, 0, 1000));

    odometry.on_armed_row(row(50, 50, 1000));

    const OdometryState& state = odometry.state();
    EXPECT_EQ(state.restarts, 0u);
    EXPECT_EQ(state.gaps, 0u);
    EXPECT_NEAR(state.pose.x_m, 0.005, tiny);
    EXPECT_NEAR(state.forward_m_s, 0.0, tiny);
}

TEST(WheelOdometry, BreakSequenceStopsADisarmCountingAsAGap)
{
    WheelOdometry odometry {test_config};
    odometry.on_armed_row(row(0, 0, 1000));

    odometry.break_sequence();
    odometry.on_armed_row(row(50, 50, 9000));

    const OdometryState& state = odometry.state();
    EXPECT_EQ(state.gaps, 0u);
    EXPECT_NEAR(state.pose.x_m, 0.005, tiny);
    EXPECT_NEAR(state.forward_m_s, 0.0, tiny);
}

TEST(WheelOdometry, GyroHeadingIntegratesGzAndLeavesThePoseAlone)
{
    WheelOdometry odometry {test_config};
    WheelSample sample = row(0, 0, 1000);
    sample.yaw_rate_ddeg_s = 900;  // 90 degrees per second
    odometry.on_armed_row(sample);

    // Ten more rows at 100 ms: one second at 90 degrees per second.
    const std::uint32_t row_period_ms {100};
    for (std::uint32_t index = 1; index <= 10; ++index)
    {
        sample.uptime_ms = 1000 + index * row_period_ms;
        odometry.on_armed_row(sample);
    }

    const OdometryState& state = odometry.state();
    EXPECT_NEAR(state.gyro_heading_rad, pi / 2.0, tiny);
    EXPECT_NEAR(state.pose.heading_rad, 0.0, tiny);
    EXPECT_NEAR(state.yaw_rate_rad_s, 0.0, tiny);
}

TEST(WheelOdometry, ResetZeroesPoseGyroHeadingAndCounters)
{
    WheelOdometry odometry {test_config};
    WheelSample sample = row(500, 700, 1000);
    sample.yaw_rate_ddeg_s = 300;
    odometry.on_armed_row(sample);
    sample.uptime_ms = 1100;
    odometry.on_armed_row(sample);
    sample.uptime_ms = 2000;
    odometry.on_armed_row(sample);

    odometry.reset();

    const OdometryState& state = odometry.state();
    EXPECT_EQ(state.rows, 0u);
    EXPECT_EQ(state.gaps, 0u);
    EXPECT_NEAR(state.pose.x_m, 0.0, tiny);
    EXPECT_NEAR(state.pose.y_m, 0.0, tiny);
    EXPECT_NEAR(state.pose.heading_rad, 0.0, tiny);
    EXPECT_NEAR(state.gyro_heading_rad, 0.0, tiny);

    // The first row after a reset has no previous row.
    sample.uptime_ms = 9000;
    odometry.on_armed_row(sample);
    EXPECT_EQ(odometry.state().gaps, 0u);
}
