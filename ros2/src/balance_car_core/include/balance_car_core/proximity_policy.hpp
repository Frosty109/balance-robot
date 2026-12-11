// Proximity run policy: advance only while the sonar shows clear space, otherwise latch HOLD.
#pragma once

#include "balance_car_core/telemetry.hpp"

#include <chrono>
#include <cstdint>
#include <optional>

namespace balance_car::core
{

enum class ProximityState : std::uint8_t
{
    disabled,
    ready,
    advance,
    hold,
};

enum class HoldReason : std::uint8_t
{
    none,
    obstacle,
    invalid_reading,
    range_stale,
};

enum class RunRequest : std::uint8_t
{
    accepted,
    wrong_state,
    range_stale,
    not_clear,
};

struct ProximityLimits
{
    std::int32_t advance_mm_s {50};
    std::uint32_t stop_mm {400};                    // closer than this ends the run
    std::uint32_t release_mm {500};                 // a reading counts as clear from here up
    int release_count {3};                          // clear readings in a row before a run
    std::chrono::milliseconds max_range_age {350};  // Range is nominally 10hz
    std::chrono::milliseconds max_run {5000};
};

class ProximityPolicy
{
public:
    using Clock = std::chrono::steady_clock;

    explicit ProximityPolicy(ProximityLimits limits);

    // Arming gives ready; a disarm returns to disabled from any state
    void set_armed(bool armed);

    void on_range(const RangeReading& reading, Clock::time_point now);

    // Operator requests: start() from ready, resume() from hold. Both need fresh clear space.
    [[nodiscard]] RunRequest start(Clock::time_point now);
    [[nodiscard]] RunRequest resume(Clock::time_point now);

    // Operator abort: ends a run without latching hold.
    void stop();

    // Runs the time checks first, so a stale or over long run reads as zero.
    [[nodiscard]] std::int32_t forward_mm_s(Clock::time_point now);

    [[nodiscard]] ProximityState state() const { return state_; }
    [[nodiscard]] HoldReason hold_reason() const { return hold_reason_; }

private:
    struct LastRange
    {
        std::uint32_t sequence;
        Clock::time_point received;
    };

    [[nodiscard]] bool range_is_fresh(Clock::time_point now) const;
    [[nodiscard]] RunRequest begin_run(Clock::time_point now);
    void hold(HoldReason reason);

    ProximityLimits limits_;
    ProximityState state_ {ProximityState::disabled};
    HoldReason hold_reason_ {HoldReason::none};
    std::optional<LastRange> last_range_;
    int clear_streak_ {0};
    Clock::time_point run_started_ {};
};

}  // namespace balance_car::core
