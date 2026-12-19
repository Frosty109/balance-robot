// Wheel odometry node: /car/armed_telemetry and /car/armed in, /car/odom out. Commands nothing.
#include "balance_car_odometry/odometry_conversion.hpp"

#include <balance_car_core/odometry.hpp>
#include <balance_car_interfaces/msg/armed_telemetry.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_srvs/srv/trigger.hpp>
#include <tf2_ros/transform_broadcaster.h>

#include <cstdint>
#include <exception>
#include <memory>
#include <numbers>
#include <stdexcept>

namespace balance_car::odometry
{

namespace
{

constexpr double deg_per_rad {180.0 / std::numbers::pi};
// A gap limit over 10 s would never report a lost row.
constexpr std::int64_t max_row_gap_limit_ms {10000};
constexpr std::size_t odom_queue_depth {10};

using Odometry = nav_msgs::msg::Odometry;
using TelemetryMsg = balance_car_interfaces::msg::ArmedTelemetry;
using Trigger = std_srvs::srv::Trigger;

}  // namespace

class WheelOdometryNode : public rclcpp::Node
{
public:
    WheelOdometryNode()
        : rclcpp::Node {"wheel_odometry"},
        odometry_ {read_config()}
    {
        const bool publish_tf = declare_parameter<bool>("publish_tf", false);
        if (publish_tf)
        {
            tf_broadcaster_ = std::make_unique<tf2_ros::TransformBroadcaster>(*this);
        }
        odom_publisher_ = create_publisher<Odometry>("/car/odom", rclcpp::QoS {odom_queue_depth});
        telemetry_subscription_ = create_subscription<TelemetryMsg>(
            "/car/armed_telemetry", rclcpp::SensorDataQoS(),
            [this](const TelemetryMsg& message) { on_telemetry(message); });
        armed_subscription_ = create_subscription<std_msgs::msg::Bool>(
            "/car/armed", rclcpp::QoS {1},
            [this](const std_msgs::msg::Bool& message) { on_armed(message); });
        reset_service_ = create_service<Trigger>(
            "/odom/reset",
            [this](const Trigger::Request::SharedPtr, Trigger::Response::SharedPtr response)
            { on_reset(*response); });
    }

private:
    core::OdometryConfig read_config()
    {
        const core::OdometryConfig defaults;
        // 172 mm is the 2026-12-19 rule measurement, +-3 mm; a floor turn corrects it.
        constexpr double measured_track_mm {172.0};

        core::OdometryConfig config;
        config.counts_per_mm = declare_parameter<double>("counts_per_mm", defaults.counts_per_mm);
        config.track_mm = declare_parameter<double>("track_mm", measured_track_mm);
        const std::int64_t max_row_gap_ms =
            declare_parameter<std::int64_t>("max_row_gap_ms", defaults.max_row_gap_ms);
        if (max_row_gap_ms <= defaults.min_row_gap_ms || max_row_gap_ms > max_row_gap_limit_ms)
        {
            throw std::invalid_argument {"max_row_gap_ms must be between 51 and 10000"};
        }
        config.max_row_gap_ms = static_cast<std::uint32_t>(max_row_gap_ms);

        RCLCPP_INFO(get_logger(), "%.3f counts/mm, track %.1f mm, row gap limit %ld ms",
                    config.counts_per_mm, config.track_mm, max_row_gap_ms);
        return config;
    }

    void on_telemetry(const TelemetryMsg& message)
    {
        const std::uint32_t gaps_before = odometry_.state().gaps;
        const std::uint32_t restarts_before = odometry_.state().restarts;
        odometry_.on_armed_row(sample_from_msg(message));

        const core::OdometryState& state = odometry_.state();
        if (state.gaps != gaps_before)
        {
            RCLCPP_INFO(get_logger(), "late row at t=%u ms: travel probably lost (%u gaps)",
                        message.uptime_ms, state.gaps);
        }
        if (state.restarts != restarts_before)
        {
            RCLCPP_INFO(get_logger(), "uptime went backwards at t=%u ms: MCU restart (%u)",
                        message.uptime_ms, state.restarts);
        }

        const Odometry odometry = odometry_message(state, message.header.stamp);
        odom_publisher_->publish(odometry);
        if (tf_broadcaster_)
        {
            tf_broadcaster_->sendTransform(transform_message(odometry));
        }
    }

    void on_armed(const std_msgs::msg::Bool& message)
    {
        const bool is_disarm {was_armed_ && !message.data};
        if (is_disarm)
        {
            odometry_.break_sequence();
            log_pose("disarm");
        }
        was_armed_ = message.data;
    }

    void on_reset(Trigger::Response& response)
    {
        log_pose("reset");
        odometry_.reset();
        response.success = true;
        response.message = "pose and counters zeroed";
    }

    void log_pose(const char* event)
    {
        const core::OdometryState& state = odometry_.state();
        const double heading_deg = state.pose.heading_rad * deg_per_rad;
        const double gyro_heading_deg = state.gyro_heading_rad * deg_per_rad;
        RCLCPP_INFO(get_logger(),
                    "pose at %s: x %.3f m, y %.3f m, heading %.1f deg (gyro %.1f deg), "
                    "%u rows, %u gaps, %u restarts",
                    event, state.pose.x_m, state.pose.y_m, heading_deg, gyro_heading_deg,
                    state.rows, state.gaps, state.restarts);
    }

    core::WheelOdometry odometry_;
    // The value of the last /car/armed message; false until the first one arrives.
    bool was_armed_ {false};
    std::unique_ptr<tf2_ros::TransformBroadcaster> tf_broadcaster_;
    rclcpp::Publisher<Odometry>::SharedPtr odom_publisher_;
    rclcpp::Subscription<TelemetryMsg>::SharedPtr telemetry_subscription_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr armed_subscription_;
    rclcpp::Service<Trigger>::SharedPtr reset_service_;
};

}  // namespace balance_car::odometry

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    int status = 0;
    try
    {
        rclcpp::spin(std::make_shared<balance_car::odometry::WheelOdometryNode>());
    }
    catch (const std::exception& error)
    {
        RCLCPP_FATAL(rclcpp::get_logger("wheel_odometry"), "%s", error.what());
        status = 1;
    }
    rclcpp::shutdown();
    return status;
}
