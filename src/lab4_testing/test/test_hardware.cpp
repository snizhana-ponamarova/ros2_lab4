#include "lab4_testing/battery_monitor.hpp"
#include "mock_hardware_logger.hpp"
#include <chrono>
#include <thread>
using namespace std::chrono_literals;
using ::testing::FloatEq;

TEST(HardwareLoggerTest, LowVoltageCallsHardware) {
    rclcpp::init(0, nullptr);
    struct Shutdown { ~Shutdown() { rclcpp::shutdown(); } } shutdown;
    auto hardware = std::make_shared<::testing::StrictMock<MockHardwareLogger>>();
    auto options = rclcpp::NodeOptions().arguments({"--ros-args", "-r", "__ns:=/lab4_hardware_test"});
    auto node = std::make_shared<BatteryMonitor>(hardware, options);
    auto probe = std::make_shared<rclcpp::Node>("probe", "/lab4_hardware_test");
    auto publisher = probe->create_publisher<std_msgs::msg::Float32>("battery_voltage", 10);
    rclcpp::executors::SingleThreadedExecutor executor;
    executor.add_node(node);
    executor.add_node(probe);
    auto deadline = std::chrono::steady_clock::now() + 8s;
    while (publisher->get_subscription_count() == 0 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(10ms);
    }
    ASSERT_GT(publisher->get_subscription_count(), 0u);
    bool called = false;
    EXPECT_CALL(*hardware, logCriticalFault("UNDER_VOLTAGE", FloatEq(9.8f)))
        .WillOnce([&](const std::string&, float) { called = true; });
    EXPECT_CALL(*hardware, setStatusLed(RED)).Times(1);
    std_msgs::msg::Float32 message;
    message.data = 9.8f;
    publisher->publish(message);
    deadline = std::chrono::steady_clock::now() + 2s;
    while (!called && std::chrono::steady_clock::now() < deadline) {
        executor.spin_some();
        std::this_thread::sleep_for(5ms);
    }
    EXPECT_TRUE(called);
}
