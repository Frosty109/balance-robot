// The message-to-core conversion the proximity node feeds its policy with.
#include "balance_car_proximity/range_conversion.hpp"

#include <gtest/gtest.h>

using balance_car::core::RangeReading;
using balance_car::core::RangeStatus;
using balance_car::proximity::from_msg;
using Msg = balance_car_interfaces::msg::RangeReading;

TEST(RangeConversionTest, CopiesEveryField)
{
    Msg msg;
    msg.sequence = 42;
    msg.completed_ms = 12345;
    msg.distance_mm = 563;
    msg.status = Msg::STATUS_VALID;
    msg.reported_age_ms = 7;

    const RangeReading reading = from_msg(msg);
    EXPECT_EQ(reading.sequence, 42u);
    EXPECT_EQ(reading.completed_ms, 12345u);
    EXPECT_EQ(reading.distance_mm, 563u);
    EXPECT_EQ(reading.status, RangeStatus::valid);
    EXPECT_EQ(reading.reported_age_ms, 7u);
}

TEST(RangeConversionTest, UnknownStatusCodeIsNotValid)
{
    Msg msg;
    msg.distance_mm = 800;
    msg.status = 200;
    EXPECT_NE(from_msg(msg).status, RangeStatus::valid);
}
