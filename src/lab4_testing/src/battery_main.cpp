#include "lab4_testing/battery_monitor.hpp"

class ConsoleHardwareLogger : public HardwareLogger {
public:
    void logCriticalFault(const std::string& reason, float voltage) override {
        RCLCPP_ERROR(rclcpp::get_logger("hardware"), "%s: %.2f V", reason.c_str(), voltage);
    }
    void setStatusLed(int color_code) override {
        RCLCPP_INFO(rclcpp::get_logger("hardware"), "LED: %s", color_code == GREEN ? "GREEN" : "RED");
    }
};

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<BatteryMonitor>(std::make_shared<ConsoleHardwareLogger>()));
    rclcpp::shutdown();
    return 0;
}
