// The proximity policy's rules: advance only on fresh clear space, and latch HOLD otherwise.
#include "balance_car_core/proximity_policy.hpp"

#include <gtest/gtest.h>

using namespace balance_car::core;
using namespace std::chrono_literals;

namespace
{

using TimePoint = ProximityPolicy::Clock::time_point;

const TimePoint t0 {};                               // the tests only use differences from it
const auto range_period = 100ms;                     // RANGE is nominally 10 Hz
const std::uint32_t clear_mm = 800;
const std::uint32_t near_mm = 390;

// advance 50 mm/s, stop under 400 mm, clear from 500 mm, 3 in a row, 350 ms stale, 1 s run
const ProximityLimits test_limits {50, 400, 500, 3, 350ms, 1000ms};

RangeReading make_reading(std::uint32_t sequence, std::uint32_t distance_mm, RangeStatus status)
{
    RangeReading reading;
    reading.sequence = sequence;
    reading.distance_mm = distance_mm;
    reading.status = status;
    return reading;
}

// Feeds `count` clear readings one period apart; returns the time of the last one.
TimePoint feed_clear(ProximityPolicy& policy, std::uint32_t first_sequence, int count,
                     TimePoint first_time)
{
    TimePoint when = first_time;
    for (int i = 0; i < count; ++i)
    {
        if (i > 0)
        {
            when += range_period;
        }
        const std::uint32_t sequence = first_sequence + static_cast<std::uint32_t>(i);
        policy.on_range(make_reading(sequence, clear_mm, RangeStatus::valid), when);
    }
    return when;
}

// An armed policy that has just started a run; `now` is left at the start time.
ProximityPolicy advancing_policy(TimePoint& now)
{
    ProximityPolicy policy {test_limits};
    policy.set_armed(true);
    now = feed_clear(policy, 1, 3, t0);
    EXPECT_EQ(policy.start(now), RunRequest::accepted);
    return policy;
}

}  // namespace

TEST(ProximityPolicyTest, DisabledUntilArmedAndDisarmAlwaysDisables)
{
    ProximityPolicy policy {test_limits};
    const TimePoint last = feed_clear(policy, 1, 3, t0);
    EXPECT_EQ(policy.state(), ProximityState::disabled);
    EXPECT_EQ(policy.start(last), RunRequest::wrong_state);

    policy.set_armed(true);
    EXPECT_EQ(policy.state(), ProximityState::ready);
    EXPECT_EQ(policy.start(last), RunRequest::accepted);

    policy.set_armed(false);
    EXPECT_EQ(policy.state(), ProximityState::disabled);
    EXPECT_EQ(policy.forward_mm_s(last), 0);
}

TEST(ProximityPolicyTest, StartNeedsThreeClearReadingsInARow)
{
    ProximityPolicy policy {test_limits};
    policy.set_armed(true);
    EXPECT_EQ(policy.start(t0), RunRequest::range_stale);

    const TimePoint second = feed_clear(policy, 1, 2, t0);
    EXPECT_EQ(policy.start(second), RunRequest::not_clear);

    const TimePoint third = second + range_period;
    policy.on_range(make_reading(3, clear_mm, RangeStatus::valid), third);
    EXPECT_EQ(policy.start(third), RunRequest::accepted);
    EXPECT_EQ(policy.forward_mm_s(third), 50);
}

TEST(ProximityPolicyTest, StartRefusedWhenClearReadingsHaveGoneStale)
{
    ProximityPolicy policy {test_limits};
    policy.set_armed(true);
    const TimePoint last = feed_clear(policy, 1, 3, t0);
    EXPECT_EQ(policy.start(last + 351ms), RunRequest::range_stale);
    EXPECT_EQ(policy.state(), ProximityState::ready);
}

TEST(ProximityPolicyTest, NearReadingLatchesHold)
{
    TimePoint now;
    ProximityPolicy policy = advancing_policy(now);
    now += range_period;
    policy.on_range(make_reading(4, near_mm, RangeStatus::valid), now);
    EXPECT_EQ(policy.state(), ProximityState::hold);
    EXPECT_EQ(policy.hold_reason(), HoldReason::obstacle);
    EXPECT_EQ(policy.forward_mm_s(now), 0);

    // Clear space alone does not restart the run.
    now = feed_clear(policy, 5, 3, now + range_period);
    EXPECT_EQ(policy.state(), ProximityState::hold);
    EXPECT_EQ(policy.forward_mm_s(now), 0);
}

TEST(ProximityPolicyTest, ReadingBetweenStopAndReleaseKeepsAdvancing)
{
    TimePoint now;
    ProximityPolicy policy = advancing_policy(now);
    now += range_period;
    policy.on_range(make_reading(4, 450, RangeStatus::valid), now);
    EXPECT_EQ(policy.state(), ProximityState::advance);
    EXPECT_EQ(policy.forward_mm_s(now), 50);
}

TEST(ProximityPolicyTest, SingleInvalidReadingLatchesHold)
{
    TimePoint now;
    ProximityPolicy policy = advancing_policy(now);
    now += range_period;
    policy.on_range(make_reading(4, 0, RangeStatus::timeout), now);
    EXPECT_EQ(policy.state(), ProximityState::hold);
    EXPECT_EQ(policy.hold_reason(), HoldReason::invalid_reading);
}

TEST(ProximityPolicyTest, StaleRangeLatchesHold)
{
    TimePoint now;
    ProximityPolicy policy = advancing_policy(now);
    EXPECT_EQ(policy.forward_mm_s(now + 350ms), 50);
    EXPECT_EQ(policy.forward_mm_s(now + 351ms), 0);
    EXPECT_EQ(policy.state(), ProximityState::hold);
    EXPECT_EQ(policy.hold_reason(), HoldReason::range_stale);
}

TEST(ProximityPolicyTest, RepeatedSequenceDoesNotRefreshTheRange)
{
    TimePoint now;
    ProximityPolicy policy = advancing_policy(now);
    policy.on_range(make_reading(3, clear_mm, RangeStatus::valid), now + 300ms);
    EXPECT_EQ(policy.forward_mm_s(now + 351ms), 0);
    EXPECT_EQ(policy.hold_reason(), HoldReason::range_stale);
}

TEST(ProximityPolicyTest, RunEndsAtMaxRunAndReturnsToReady)
{
    TimePoint now;
    ProximityPolicy policy = advancing_policy(now);
    const TimePoint started = now;
    now = feed_clear(policy, 4, 10, started + range_period);
    EXPECT_EQ(now - started, 1000ms);
    EXPECT_EQ(policy.forward_mm_s(now - 1ms), 50);
    EXPECT_EQ(policy.forward_mm_s(now), 0);
    EXPECT_EQ(policy.state(), ProximityState::ready);
}

TEST(ProximityPolicyTest, ResumeNeedsNewClearReadingsAndAnOperatorRequest)
{
    TimePoint now;
    ProximityPolicy policy = advancing_policy(now);
    now += range_period;
    policy.on_range(make_reading(4, near_mm, RangeStatus::valid), now);
    EXPECT_EQ(policy.start(now), RunRequest::wrong_state);
    EXPECT_EQ(policy.resume(now), RunRequest::not_clear);

    now = feed_clear(policy, 5, 2, now + range_period);
    EXPECT_EQ(policy.resume(now), RunRequest::not_clear);

    now += range_period;
    policy.on_range(make_reading(7, clear_mm, RangeStatus::valid), now);
    EXPECT_EQ(policy.resume(now), RunRequest::accepted);
    EXPECT_EQ(policy.hold_reason(), HoldReason::none);
    EXPECT_EQ(policy.forward_mm_s(now), 50);
}

TEST(ProximityPolicyTest, StopEndsARunWithoutLatchingHold)
{
    TimePoint now;
    ProximityPolicy policy = advancing_policy(now);
    policy.stop();
    EXPECT_EQ(policy.state(), ProximityState::ready);
    EXPECT_EQ(policy.forward_mm_s(now), 0);
}
