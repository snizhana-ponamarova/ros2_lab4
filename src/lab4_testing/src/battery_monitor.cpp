#include "lab4_testing/battery_monitor.hpp"
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <utility>
using namespace std::chrono_literals;

BatteryMonitor::BatteryMonitor(std::shared_ptr<HardwareLogger> hardware,
                               const rclcpp::NodeOptions& options)
    : rclcpp::Node("battery_monitor", options), hardware_(std::move(hardware)) {
    if (!hardware_) throw std::invalid_argument("Hardware logger is required");
    publisher_ = create_publisher<Stop>("emergency_stop", 10);
    subscription_ = create_subscription<Voltage>("battery_voltage", 10,
        [this](Voltage::UniquePtr msg) { onVoltage(msg->data); });
    timer_ = create_wall_timer(1s, [this]() { onWatchdog(); });
    service_ = create_service<Reset>("reset_fault",
        [this](const std::shared_ptr<Reset::Request>,
               std::shared_ptr<Reset::Response> response) { onReset(*response); });
}

void BatteryMonitor::publishStop(bool stop) {
    Stop msg;
    msg.data = stop;
    publisher_->publish(msg);
}

void BatteryMonitor::activateFault(const std::string& reason, float voltage) {
    fault_ = true;
    hardware_->logCriticalFault(reason, voltage);
    hardware_->setStatusLed(RED);
    publishStop(true);
}

void BatteryMonitor::onVoltage(float voltage) {
    received_ = std::isfinite(voltage);
    if (!received_) return;
    last_voltage_ = voltage;
    ticks_ = 0;
    timeout_reported_ = false;
    if (voltage < MIN_VOLTAGE) {
        if (!undervoltage_reported_) {
            undervoltage_reported_ = true;
            activateFault("UNDER_VOLTAGE", voltage);
        }
        return;
    }
    undervoltage_reported_ = false;
    if (!fault_) {
        hardware_->setStatusLed(GREEN);
        publishStop(false);
    }
}

void BatteryMonitor::onWatchdog() {
    if (ticks_ < TIMEOUT_TICKS) ++ticks_;
    if (ticks_ >= TIMEOUT_TICKS && !timeout_reported_) {
        timeout_reported_ = true;
        activateFault("SENSOR_TIMEOUT", 0.0f);
    }
}

void BatteryMonitor::onReset(Reset::Response& response) {
    if (!received_ || ticks_ >= TIMEOUT_TICKS || last_voltage_ < MIN_VOLTAGE) {
        response.success = false;
        response.message = "Voltage is not safe or data is stale";
        return;
    }
    fault_ = false;
    timeout_reported_ = false;
    undervoltage_reported_ = false;
    hardware_->setStatusLed(GREEN);
    publishStop(false);
    response.success = true;
    response.message = "Fault reset";
}
