#include "balance_car_proximity/range_conversion.hpp"

#include <utility>

namespace balance_car::proximity
{
namespace
{

using Msg = balance_car_interfaces::msg::RangeReading;
using core::RangeStatus;

// from_msg() relies on the message's status codes equalling the core enum's values.
static_assert(Msg::STATUS_STARTING == std::to_underlying(RangeStatus::starting));
static_assert(Msg::STATUS_VALID == std::to_underlying(RangeStatus::valid));
static_assert(Msg::STATUS_NO_ECHO == std::to_underlying(RangeStatus::no_echo));
static_assert(Msg::STATUS_TIMEOUT == std::to_underlying(RangeStatus::timeout));
static_assert(Msg::STATUS_OUT_OF_RANGE == std::to_underlying(RangeStatus::out_of_range));
static_assert(Msg::STATUS_CAPTURE_ERROR == std::to_underlying(RangeStatus::capture_error));

}  // namespace

core::RangeReading from_msg(const Msg& msg)
{
    core::RangeReading reading;
    reading.sequence = msg.sequence;
    reading.completed_ms = msg.completed_ms;
    reading.distance_mm = msg.distance_mm;
    reading.status = core::range_status_from_code(msg.status);
    reading.reported_age_ms = msg.reported_age_ms;
    return reading;
}

}  // namespace balance_car::proximity
