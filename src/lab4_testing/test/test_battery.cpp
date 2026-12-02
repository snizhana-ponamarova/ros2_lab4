#include "lab4_testing/battery_monitor.hpp"
#include "mock_hardware_logger.hpp"
#include <gtest/gtest.h>
using ::testing::_;
using ::testing::FloatEq;
using ::testing::Field;

class BatteryMonitorTest : public ::testing::Test {
protected:
    using Voltage = std_msgs::msg::Float32;
    using Stop = std_msgs::msg::Bool;
    using Reset = std_srvs::srv::Trigger;
    std::shared_ptr<::testing::StrictMock<MockHardwareLogger>> hardware;
    std::shared_ptr<BatteryMonitor> node;

    void SetUp() override {
        hardware = std::make_shared<::testing::StrictMock<MockHardwareLogger>>();
        node = std::make_shared<BatteryMonitor>(hardware);
    }
    void TearDown() override {
        node.reset();
        hardware.reset();
    }
    void sendVoltage(float value) {
        auto subscription = rtest::findSubscription<Voltage>(node, "/battery_voltage");
        ASSERT_TRUE(subscription);
        auto msg = std::make_shared<Voltage>();
        msg->data = value;
        subscription->handle_message(msg);
    }
};

TEST_F(BatteryMonitorTest, NormalOperation) {
    auto publisher = rtest::findPublisher<Stop>(node, "/emergency_stop");
    ASSERT_TRUE(publisher);
    Stop expected;
    expected.data = false;
    EXPECT_CALL(*hardware, logCriticalFault(_, _)).Times(0);
    EXPECT_CALL(*hardware, setStatusLed(GREEN)).Times(1);
    EXPECT_CALL(*publisher, publish(expected)).Times(1);
    sendVoltage(12.4f);
}

TEST_F(BatteryMonitorTest, UnderVoltageProtection) {
    auto publisher = rtest::findPublisher<Stop>(node, "/emergency_stop");
    ASSERT_TRUE(publisher);
    Stop expected;
    expected.data = true;
    EXPECT_CALL(*hardware, logCriticalFault("UNDER_VOLTAGE", FloatEq(9.8f))).Times(1);
    EXPECT_CALL(*hardware, setStatusLed(RED)).Times(1);
    EXPECT_CALL(*publisher, publish(expected)).Times(1);
    sendVoltage(9.8f);
    sendVoltage(9.8f);
}

TEST_F(BatteryMonitorTest, WatchdogTimeout) {
    auto publisher = rtest::findPublisher<Stop>(node, "/emergency_stop");
    ASSERT_TRUE(publisher);
    const auto timers = rtest::findTimers(node);
    ASSERT_EQ(timers.size(), 1u);
    Stop expected;
    expected.data = true;
    EXPECT_CALL(*hardware, logCriticalFault(_, _)).Times(0);
    EXPECT_CALL(*hardware, setStatusLed(_)).Times(0);
    EXPECT_CALL(*publisher, publish(_)).Times(0);
    timers[0]->execute_callback(nullptr);
    timers[0]->execute_callback(nullptr);
    ASSERT_TRUE(::testing::Mock::VerifyAndClearExpectations(hardware.get()));
    ASSERT_TRUE(::testing::Mock::VerifyAndClearExpectations(&*publisher));
    EXPECT_CALL(*hardware, logCriticalFault("SENSOR_TIMEOUT", FloatEq(0.0f))).Times(1);
    EXPECT_CALL(*hardware, setStatusLed(RED)).Times(1);
    EXPECT_CALL(*publisher, publish(expected)).Times(1);
    timers[0]->execute_callback(nullptr);
    timers[0]->execute_callback(nullptr);
}

TEST_F(BatteryMonitorTest, ResetFaultService) {
    auto publisher = rtest::findPublisher<Stop>(node, "/emergency_stop");
    auto service = rtest::findService<Reset>(node, "/reset_fault");
    ASSERT_TRUE(publisher);
    ASSERT_TRUE(service);
    Stop stop;
    stop.data = true;
    Stop resume;
    resume.data = false;
    ::testing::InSequence sequence;
    EXPECT_CALL(*hardware, logCriticalFault("UNDER_VOLTAGE", FloatEq(9.8f))).Times(1);
    EXPECT_CALL(*hardware, setStatusLed(RED)).Times(1);
    EXPECT_CALL(*publisher, publish(stop)).Times(1);
    EXPECT_CALL(*hardware, setStatusLed(GREEN)).Times(1);
    EXPECT_CALL(*publisher, publish(resume)).Times(1);
    EXPECT_CALL(*service, send_response(_, Field(&Reset::Response::success, true))).Times(1);
    sendVoltage(9.8f);
    sendVoltage(12.0f);
    service->handle_request(std::make_shared<rmw_request_id_t>(), std::make_shared<Reset::Request>());
}

int main(int argc, char** argv) {
    ::testing::InitGoogleMock(&argc, argv);
    rclcpp::init(argc, argv);
    int result = RUN_ALL_TESTS();
    rclcpp::shutdown();
    return result;
}
