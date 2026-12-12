// Sonar-guarded forward run: /car/range and /car/armed in, /car/cmd_vel out while clear.
#include "balance_car_proximity/range_conversion.hpp"

#include <balance_car_core/proximity_policy.hpp>
#include <balance_car_interfaces/msg/range_reading.hpp>
#include <geometry_msgs/msg/twist.hpp>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_srvs/srv/trigger.hpp>

#include <chrono>
#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

namespace balance_car::proximity
{

namespace
{

constexpr std::chrono::milliseconds tick_period {50};
// The bridge publishes /car/armed every 100 ms, so three missed messages mean it has gone.
constexpr std::chrono::milliseconds max_armed_age {300};
constexpr double mm_per_m {1000.0};
// Upper bound for every parameter: 100 s as milliseconds, 100 m as millimetres.
constexpr std::int64_t max_parameter {100000};

using Clock = core::ProximityPolicy::Clock;
using RangeMsg = balance_car_interfaces::msg::RangeReading;
using Trigger = std_srvs::srv::Trigger;
using Twist = geometry_msgs::msg::Twist;

const char* name_of(core::ProximityState state)
{
    switch (state)
    {
    case core::ProximityState::disabled: return "disabled";
    case core::ProximityState::ready: return "ready";
    case core::ProximityState::advance: return "advance";
    case core::ProximityState::hold: return "hold";
    }
    return "unknown";
}

const char* name_of(core::HoldReason reason)
{
    switch (reason)
    {
    case core::HoldReason::none: return "none";
    case core::HoldReason::obstacle: return "obstacle";
    case core::HoldReason::invalid_reading: return "invalid_reading";
    case core::HoldReason::range_stale: return "range_stale";
    }
    return "unknown";
}

const char* name_of(core::RunRequest result)
{
    switch (result)
    {
    case core::RunRequest::accepted: return "accepted";
    case core::RunRequest::wrong_state: return "wrong_state";
    case core::RunRequest::range_stale: return "range_stale";
    case core::RunRequest::not_clear: return "not_clear";
    }
    return "unknown";
}

}  // namespace

class ProximityStopNode : public rclcpp::Node
{
public:
    ProximityStopNode()
        : rclcpp::Node {"proximity_stop"},
        policy_ {read_limits()}
    {
        command_publisher_ = create_publisher<Twist>("/car/cmd_vel", rclcpp::QoS {1});
        range_subscription_ = create_subscription<RangeMsg>(
            "/car/range", rclcpp::SensorDataQoS(),
            [this](const RangeMsg& message) { on_range(message); });
        armed_subscription_ = create_subscription<std_msgs::msg::Bool>(
            "/car/armed", rclcpp::QoS {1},
            [this](const std_msgs::msg::Bool& message) { on_armed(message); });
        start_service_ = create_service<Trigger>(
            "/proximity/start",
            [this](const Trigger::Request::SharedPtr, Trigger::Response::SharedPtr response)
            { on_start(*response); });
        resume_service_ = create_service<Trigger>(
            "/proximity/resume",
            [this](const Trigger::Request::SharedPtr, Trigger::Response::SharedPtr response)
            { on_resume(*response); });
        stop_service_ = create_service<Trigger>(
            "/proximity/stop",
            [this](const Trigger::Request::SharedPtr, Trigger::Response::SharedPtr response)
            { on_stop(*response); });
        timer_ = create_wall_timer(tick_period, [this] { on_tick(); });
    }

private:
    // Declares one integer parameter and refuses a value outside 1 to max_parameter.
    std::int64_t bounded_parameter(const std::string& name, std::int64_t default_value)
    {
        const std::int64_t value = declare_parameter<std::int64_t>(name, default_value);
        if (value < 1 || value > max_parameter)
        {
            throw std::invalid_argument {name + " must be between 1 and 100000"};
        }
        return value;
    }

    core::ProximityLimits read_limits()
    {
        const std::int64_t advance_mm_s = bounded_parameter("advance_mm_s", 50);
        const std::int64_t stop_mm = bounded_parameter("stop_mm", 400);
        const std::int64_t release_mm = bounded_parameter("release_mm", 500);
        const std::int64_t release_count = bounded_parameter("release_count", 3);
        const std::int64_t max_range_age_ms = bounded_parameter("max_range_age_ms", 350);
        const std::int64_t max_run_ms = bounded_parameter("max_run_ms", 5000);
        if (release_mm < stop_mm)
        {
            throw std::invalid_argument {"release_mm must not be below stop_mm"};
        }

        core::ProximityLimits limits;
        limits.advance_mm_s = static_cast<std::int32_t>(advance_mm_s);
        limits.stop_mm = static_cast<std::uint32_t>(stop_mm);
        limits.release_mm = static_cast<std::uint32_t>(release_mm);
        limits.release_count = static_cast<int>(release_count);
        limits.max_range_age = std::chrono::milliseconds {max_range_age_ms};
        limits.max_run = std::chrono::milliseconds {max_run_ms};
        RCLCPP_INFO(get_logger(),
                    "advance %ld mm/s, stop under %ld mm, clear from %ld mm x%ld, run up to %ld ms",
                    advance_mm_s, stop_mm, release_mm, release_count, max_run_ms);
        return limits;
    }

    void on_range(const RangeMsg& message)
    {
        const Clock::time_point now = Clock::now();
        policy_.on_range(from_msg(message), now);
        // Published from here too, so a stop goes out with the reading that caused it.
        publish_for_state(now);
    }

    void on_armed(const std_msgs::msg::Bool& message)
    {
        last_armed_message_ = Clock::now();
        policy_.set_armed(message.data);
    }

    void on_tick()
    {
        const Clock::time_point now = Clock::now();
        if (!armed_is_fresh(now))
        {
            // A silent bridge may have exited, so the car's arm state is unknown.
            policy_.set_armed(false);
        }
        publish_for_state(now);
    }

    bool armed_is_fresh(Clock::time_point now) const
    {
        if (!last_armed_message_)
        {
            return false;
        }
        const auto age = now - *last_armed_message_;
        return age <= max_armed_age;
    }

    void on_start(Trigger::Response& response)
    {
        const Clock::time_point now = Clock::now();
        answer(policy_.start(now), response);
        publish_for_state(now);
    }

    void on_resume(Trigger::Response& response)
    {
        const Clock::time_point now = Clock::now();
        answer(policy_.resume(now), response);
        publish_for_state(now);
    }

    void on_stop(Trigger::Response& response)
    {
        policy_.stop();
        response.success = true;
        response.message = name_of(policy_.state());
        publish_for_state(Clock::now());
    }

    void answer(core::RunRequest result, Trigger::Response& response)
    {
        response.success = result == core::RunRequest::accepted;
        response.message = name_of(result);
    }

    void publish_for_state(Clock::time_point now)
    {
        const std::int32_t speed_mm_s = policy_.forward_mm_s(now);
        const core::ProximityState state = policy_.state();
        const bool advancing = state == core::ProximityState::advance;
        const bool was_advancing = last_state_ == core::ProximityState::advance;

        if (advancing)
        {
            Twist command;
            command.linear.x = static_cast<double>(speed_mm_s) / mm_per_m;
            command_publisher_->publish(command);
        }
        else if (was_advancing)
        {
            command_publisher_->publish(Twist {});
        }

        if (state != last_state_)
        {
            log_transition(state);
            last_state_ = state;
        }
    }

    void log_transition(core::ProximityState state)
    {
        RCLCPP_INFO(get_logger(), "%s -> %s (hold reason: %s)", name_of(last_state_),
                    name_of(state), name_of(policy_.hold_reason()));
    }

    core::ProximityPolicy policy_;
    core::ProximityState last_state_ {core::ProximityState::disabled};
    std::optional<Clock::time_point> last_armed_message_;
    rclcpp::Publisher<Twist>::SharedPtr command_publisher_;
    rclcpp::Subscription<RangeMsg>::SharedPtr range_subscription_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr armed_subscription_;
    rclcpp::Service<Trigger>::SharedPtr start_service_;
    rclcpp::Service<Trigger>::SharedPtr resume_service_;
    rclcpp::Service<Trigger>::SharedPtr stop_service_;
    rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace balance_car::proximity

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    int status = 0;
    try
    {
        rclcpp::spin(std::make_shared<balance_car::proximity::ProximityStopNode>());
    }
    catch (const std::exception& error)
    {
        RCLCPP_FATAL(rclcpp::get_logger("proximity_stop"), "%s", error.what());
        status = 1;
    }
    rclcpp::shutdown();
    return status;
}
