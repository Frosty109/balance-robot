#include "balance_car_bridge/range_mapping.hpp"
#include "balance_car_bridge/serial_link.hpp"
#include "balance_car_bridge/telemetry_mapping.hpp"

#include <balance_car_core/command_gate.hpp>
#include <balance_car_core/health_telemetry.hpp>
#include <balance_car_core/line_buffer.hpp>
#include <balance_car_core/protocol.hpp>
#include <balance_car_interfaces/msg/armed_telemetry.hpp>
#include <balance_car_interfaces/msg/range_reading.hpp>
#include <builtin_interfaces/msg/time.hpp>
#include <geometry_msgs/msg/twist.hpp>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_srvs/srv/trigger.hpp>

#include <array>
#include <chrono>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <expected>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace balance_car::bridge
{

namespace
{

constexpr std::chrono::milliseconds poll_period {10};
constexpr std::size_t max_line_length {256};
constexpr std::chrono::milliseconds frame_period {50};
constexpr std::chrono::milliseconds armed_period {100};

using Trigger = std_srvs::srv::Trigger;

// An SSH drop sends SIGHUP; as SIGINT it takes the Ctrl-C path, so the node disarms on exit.
void forward_hangup(int)
{
    std::raise(SIGINT);
}

std::expected<SerialLink, std::error_code> open_port(const std::string& port, bool control)
{
    if (control)
    {
        return SerialLink::open_read_write(port);
    }
    return SerialLink::open_read_only(port);
}

// SerialLink has no empty state, so a port that will not open stops the node before it starts.
SerialLink open_link(const std::string& port, bool control)
{
    auto link = open_port(port, control);
    if (!link)
    {
        throw std::runtime_error {"cannot open " + port + ": " + link.error().message()};
    }
    return std::move(*link);
}

}  // namespace

// Serial telemetry in; /car/range, /car/armed and /car/armed_telemetry out; control:=true adds gated frames.
class RangeBridgeNode : public rclcpp::Node
{
public:
    RangeBridgeNode()
        : rclcpp::Node {"range_bridge"},
        port_ {declare_parameter<std::string>("port", "/dev/balance_car")},
        frame_id_ {declare_parameter<std::string>("frame_id", "ultrasonic_link")},
        control_ {declare_parameter<bool>("control", false)},
        link_ {open_link(port_, control_)},
        publisher_ {create_publisher<balance_car_interfaces::msg::RangeReading>(
            "/car/range", rclcpp::SensorDataQoS())},
        timer_ {create_wall_timer(poll_period, [this] { poll_serial(); })}
    {
        armed_publisher_ = create_publisher<std_msgs::msg::Bool>("/car/armed", rclcpp::QoS {1});
        armed_timer_ = create_wall_timer(armed_period, [this] { publish_armed(); });
        telemetry_publisher_ = create_publisher<balance_car_interfaces::msg::ArmedTelemetry>(
            "/car/armed_telemetry", rclcpp::SensorDataQoS());
        if (control_)
        {
            RCLCPP_INFO(get_logger(), "control mode on %s; publishing /car/range in frame %s",
                        port_.c_str(), frame_id_.c_str());
            start_control();
        }
        else
        {
            RCLCPP_INFO(get_logger(), "reading %s read-only; publishing /car/range in frame %s",
                        port_.c_str(), frame_id_.c_str());
        }
    }

    // Every exit that unwinds passes here: Ctrl-C, SIGTERM, SIGHUP and thrown errors; SIGKILL does not.
    ~RangeBridgeNode() override
    {
        if (!control_)
        {
            return;
        }
        const auto sent = link_.write_all(" ");
        if (sent)
        {
            RCLCPP_INFO(get_logger(), "sent disarm on exit");
        }
        else
        {
            RCLCPP_ERROR(get_logger(), "could not send disarm on exit: %s",
                         sent.error().message().c_str());
        }
    }

private:
    void start_control()
    {
        command_subscription_ = create_subscription<geometry_msgs::msg::Twist>(
            "/car/cmd_vel", rclcpp::QoS {1},
            [this](const geometry_msgs::msg::Twist& command) { on_command(command); });
        arm_service_ = create_service<Trigger>(
            "/car/arm",
            [this](const Trigger::Request::SharedPtr, Trigger::Response::SharedPtr response)
            { send_request("a", *response); });
        disarm_service_ = create_service<Trigger>(
            "/car/disarm",
            [this](const Trigger::Request::SharedPtr, Trigger::Response::SharedPtr response)
            { send_request(" ", *response); });
        frame_timer_ = create_wall_timer(frame_period, [this] { send_frame(); });
    }

    // Repeated, not sent once, so a listener can tell a disarmed car from a bridge that has gone.
    void publish_armed()
    {
        std_msgs::msg::Bool message;
        message.data = gate_.armed();
        armed_publisher_->publish(message);
    }

    void on_command(const geometry_msgs::msg::Twist& command)
    {
        gate_.on_command(command.linear.x, command.angular.z, core::CommandGate::Clock::now());
    }

    void send_frame()
    {
        const core::MotionTarget target = gate_.target(core::CommandGate::Clock::now());
        const std::string frame =
            core::encode_motion(sequence_, target.forward_mm_s, target.yaw_tenths_dps);
        ++sequence_;
        const auto sent = link_.write_all(frame);
        if (!sent)
        {
            // Dropped, not retried: the next frame follows in 50 ms.
            RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 1000, "frame not sent: %s",
                                 sent.error().message().c_str());
        }
    }

    // Reports that the byte was sent; the car's ARMED, ARM REJECTED or DISARMED reply is in the log.
    void send_request(std::string_view byte, Trigger::Response& response)
    {
        const auto sent = link_.write_all(byte);
        response.success = sent.has_value();
        if (sent)
        {
            response.message = "sent";
        }
        else
        {
            response.message = sent.error().message();
            RCLCPP_ERROR(get_logger(), "could not send '%.*s': %s",
                         static_cast<int>(byte.size()), byte.data(), response.message.c_str());
        }
    }

    void poll_serial()
    {
        // One receipt stamp per timer tick. Every line in this batch arrived within the last 10 ms.
        const builtin_interfaces::msg::Time stamp = now();
        while (true)
        {
            const auto count = link_.read_some(read_buffer_);
            if (!count)
            {
                const std::string detail = count.error().message();
                const std::string reason = "Serial read failed on " + port_ + ": " + detail;
                // Propagates out of spin() to main, which logs it and exits with status 1.
                throw std::runtime_error {reason};
            }
            if (*count == 0)
            {
                return;
            }
            for (const char byte : std::span {read_buffer_}.first(*count))
            {
                handle(lines_.feed(byte), stamp);
            }
        }
    }

    void handle(const core::LineEvent& event, const builtin_interfaces::msg::Time& stamp)
    {
        if (event.kind == core::LineEventKind::too_long)
        {
            RCLCPP_WARN(get_logger(), "discarded a serial line longer than %zu characters",
                        max_line_length);
            return;
        }
        if (event.kind != core::LineEventKind::line)
        {
            return;
        }

        const std::string_view line = event.line;
        // The gate needs every line to track ARMED and the lines that disarm.
        gate_.on_car_line(line);

        // printf's %.*s takes the length as an int.
        const int line_length = static_cast<int>(line.size());
        const auto message = range_message(line, stamp, frame_id_);
        if (message)
        {
            RCLCPP_DEBUG(get_logger(), "%.*s", line_length, line.data());
            publisher_->publish(*message);
        }
        else if (message.error() != core::ParseError::wrong_line_type)
        {
            RCLCPP_WARN(get_logger(), "bad RANGE line: %.*s", line_length, line.data());
        }
        else if (const auto health = core::parse_health(line))
        {
            // Health rows arrive at 10 Hz, so they stay out of the default log level.
            RCLCPP_DEBUG(get_logger(), "%.*s", line_length, line.data());
            const auto telemetry = armed_telemetry_message(*health, stamp);
            if (telemetry)
            {
                telemetry_publisher_->publish(*telemetry);
            }
        }
        else
        {
            RCLCPP_INFO(get_logger(), "%.*s", line_length, line.data());
        }
    }

    std::string port_;
    std::string frame_id_;
    bool control_;
    SerialLink link_;
    core::LineBuffer<max_line_length> lines_;
    std::array<char, 512> read_buffer_ {};
    rclcpp::Publisher<balance_car_interfaces::msg::RangeReading>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
    core::CommandGate gate_ {core::GateLimits {}};
    std::uint8_t sequence_ {0};
    rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr command_subscription_;
    rclcpp::Service<Trigger>::SharedPtr arm_service_;
    rclcpp::Service<Trigger>::SharedPtr disarm_service_;
    rclcpp::TimerBase::SharedPtr frame_timer_;
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr armed_publisher_;
    rclcpp::TimerBase::SharedPtr armed_timer_;
    rclcpp::Publisher<balance_car_interfaces::msg::ArmedTelemetry>::SharedPtr telemetry_publisher_;
};

}  // namespace balance_car::bridge

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    // After init, so rclcpp's SIGINT handler is in place when a hangup is forwarded to it.
    std::signal(SIGHUP, balance_car::bridge::forward_hangup);
    // A closed terminal or a dead tee must not kill the bridge before it sends the disarm byte.
    std::signal(SIGPIPE, SIG_IGN);
    int status = 0;
    try
    {
        rclcpp::spin(std::make_shared<balance_car::bridge::RangeBridgeNode>());
    }
    catch (const std::exception& error)
    {
        RCLCPP_FATAL(rclcpp::get_logger("range_bridge"), "%s", error.what());
        status = 1;
    }
    rclcpp::shutdown();
    return status;
}
