// The bridge's safety rules: zero unless armed, fresh and within the caps.
#include "balance_car_core/command_gate.hpp"

#include <gtest/gtest.h>

#include <cmath>

using namespace balance_car::core;
using namespace std::chrono_literals;

namespace
{

const CommandGate::Clock::time_point t0 {};      // the tests only use differences from it
const GateLimits test_limits {50, 100, 200ms};

}  // namespace

TEST(CommandGateTest, CommandBeforeArmingIsDropped)
{
    CommandGate gate {test_limits};
    gate.on_command(0.03, 0.0, t0);
    gate.on_car_line("ARMED angle=265");
    EXPECT_EQ(gate.target(t0 + 10ms).forward_mm_s, 0);
}

TEST(CommandGateTest, FreshCommandIsConvertedToWireUnits)
{
    CommandGate gate {test_limits};
    gate.on_car_line("ARMED angle=265");
    gate.on_command(0.03, 0.1, t0);                  // 0.1 rad/s is 5.73 deg/s
    const MotionTarget target = gate.target(t0 + 150ms);
    EXPECT_EQ(target.forward_mm_s, 30);
    EXPECT_EQ(target.yaw_tenths_dps, 57);
}

TEST(CommandGateTest, StaleCommandSendsZero)
{
    CommandGate gate {test_limits};
    gate.on_car_line("ARMED angle=265");
    gate.on_command(0.03, 0.0, t0);
    EXPECT_EQ(gate.target(t0 + 200ms).forward_mm_s, 30);
    EXPECT_EQ(gate.target(t0 + 201ms).forward_mm_s, 0);
}

TEST(CommandGateTest, ClampsBothSignsAndRejectsNonFinite)
{
    CommandGate gate {test_limits};
    gate.on_car_line("ARMED angle=265");
    gate.on_command(1.0, -1.0, t0);
    EXPECT_EQ(gate.target(t0).forward_mm_s, 50);
    EXPECT_EQ(gate.target(t0).yaw_tenths_dps, -100);

    gate.on_command(std::nan(""), 0.0, t0);
    EXPECT_EQ(gate.target(t0).forward_mm_s, 0);
}

TEST(CommandGateTest, DisarmingLineClearsArmedAndCommand)
{
    CommandGate gate {test_limits};
    gate.on_car_line("ARMED angle=265");
    gate.on_command(0.03, 0.0, t0);
    gate.on_car_line("FAULT angle=4011");
    EXPECT_FALSE(gate.armed());

    gate.on_car_line("ARMED angle=100");
    EXPECT_EQ(gate.target(t0 + 10ms).forward_mm_s, 0);
}
