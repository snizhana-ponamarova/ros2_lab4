#pragma once
#include "lab4_testing/hardware_logger.hpp"
#include <rclcpp/rclcpp.hpp>
#include <memory>
#include <std_msgs/msg/float32.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_srvs/srv/trigger.hpp>

class BatteryMonitor : public rclcpp::Node {
public:
    explicit BatteryMonitor(std::shared_ptr<HardwareLogger> hardware,
        const rclcpp::NodeOptions& options = rclcpp::NodeOptions());
private:
    using Voltage = std_msgs::msg::Float32;
    using Stop = std_msgs::msg::Bool;
    using Reset = std_srvs::srv::Trigger;
    static constexpr float MIN_VOLTAGE = 10.5f;
    static constexpr int TIMEOUT_TICKS = 3;
    std::shared_ptr<HardwareLogger> hardware_;
    rclcpp::Subscription<Voltage>::SharedPtr subscription_;
    rclcpp::Publisher<Stop>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Service<Reset>::SharedPtr service_;
    bool fault_ = false;
    bool received_ = false;
    bool timeout_reported_ = false;
    bool undervoltage_reported_ = false;
    int ticks_ = 0;
    float last_voltage_ = 0.0f;
    void onVoltage(float voltage);
    void onWatchdog();
    void onReset(Reset::Response& response);
    void publishStop(bool stop);
    void activateFault(const std::string& reason, float voltage);
};
