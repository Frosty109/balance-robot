#include "balance_car_core/proximity_policy.hpp"

namespace balance_car::core
{

ProximityPolicy::ProximityPolicy(ProximityLimits limits)
    : limits_(limits)
{
}

void ProximityPolicy::set_armed(bool armed)
{
    if (!armed)
    {
        state_ = ProximityState::disabled;
        hold_reason_ = HoldReason::none;
        return;
    }
    if (state_ == ProximityState::disabled)
    {
        state_ = ProximityState::ready;
    }
}

void ProximityPolicy::on_range(const RangeReading& reading, Clock::time_point now)
{
    // A repeated sequence number is not a new measurement, so it must not refresh anything.
    if (last_range_ && last_range_->sequence == reading.sequence)
    {
        return;
    }
    const bool followed_a_gap = !range_is_fresh(now);
    last_range_ = LastRange {reading.sequence, now};

    const bool valid = reading.status == RangeStatus::valid;
    const bool clear = valid && reading.distance_mm >= limits_.release_mm;
    if (followed_a_gap)
    {
        clear_streak_ = 0;
    }
    if (clear)
    {
        ++clear_streak_;
    }
    else
    {
        clear_streak_ = 0;
    }

    if (state_ != ProximityState::advance)
    {
        return;
    }
    if (followed_a_gap)
    {
        hold(HoldReason::range_stale);
        return;
    }
    if (!valid)
    {
        hold(HoldReason::invalid_reading);
        return;
    }
    if (reading.distance_mm < limits_.stop_mm)
    {
        hold(HoldReason::obstacle);
    }
}

RunRequest ProximityPolicy::start(Clock::time_point now)
{
    if (state_ != ProximityState::ready)
    {
        return RunRequest::wrong_state;
    }
    return begin_run(now);
}

RunRequest ProximityPolicy::resume(Clock::time_point now)
{
    if (state_ != ProximityState::hold)
    {
        return RunRequest::wrong_state;
    }
    return begin_run(now);
}

void ProximityPolicy::stop()
{
    if (state_ == ProximityState::advance)
    {
        state_ = ProximityState::ready;
    }
}

std::int32_t ProximityPolicy::forward_mm_s(Clock::time_point now)
{
    if (state_ != ProximityState::advance)
    {
        return 0;
    }
    if (!range_is_fresh(now))
    {
        hold_reason_ = HoldReason::range_stale;
        state_ = ProximityState::hold;
        return 0;
    }
    const auto run_time =  now - run_started_;
    if (run_time >= limits_.max_run) 
    {
        state_ = ProximityState::ready;
        return 0;
    }
    return limits_.advance_mm_s;
}

bool ProximityPolicy::range_is_fresh(Clock::time_point now) const
{
    if (!last_range_)
    {
        return false;
    }
    const auto age = now - last_range_->received;
    return age <= limits_.max_range_age;
}

RunRequest ProximityPolicy::begin_run(Clock::time_point now)
{
    if (!range_is_fresh(now))
    {
        return RunRequest::range_stale;
    }
    if (clear_streak_ < limits_.release_count)
    {
        return RunRequest::not_clear;
    }

    hold_reason_ = HoldReason::none;
    run_started_ = now;
    state_ = ProximityState::advance;
    return RunRequest::accepted;
}

void ProximityPolicy::hold(HoldReason reason)
{
    state_ = ProximityState::hold;
    hold_reason_ = reason;
}

}  // namespace balance_car::core
