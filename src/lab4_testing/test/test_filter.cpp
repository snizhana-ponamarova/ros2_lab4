#include "lab4_testing/filter_node.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <limits>
#include <thread>
using namespace std::chrono_literals;

TEST(LowPassFilterTest, ConstantSignal) {
    EXPECT_EQ(LowPassFilter().apply({4.0, 4.0, 4.0}), (std::vector<double>{4.0, 4.0, 4.0}));
}
TEST(LowPassFilterTest, SmoothsOscillations) {
    const auto result = LowPassFilter().apply({0.0, 10.0, 0.0, 10.0});
    ASSERT_EQ(result.size(), 4u);
    EXPECT_NEAR(result[1], 5.0, 1e-9);
    EXPECT_NEAR(result[2], 2.5, 1e-9);
    EXPECT_NEAR(result[3], 6.25, 1e-9);
}
TEST(LowPassFilterTest, InvalidCoefficient) {
    EXPECT_THROW(LowPassFilter(0.0), std::invalid_argument);
}
TEST(LowPassFilterDeathTest, EmptyArray) {
    EXPECT_DEATH(LowPassFilter().apply({}), "Empty input array");
}
TEST(LowPassFilterDeathTest, NaNArray) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_DEATH(LowPassFilter().apply({1.0, nan}), "Non-finite input value");
}

class FilterNodeTest : public ::testing::Test {
protected:
    using Array = std_msgs::msg::Float64MultiArray;
    std::shared_ptr<FilterNode> node;
    rclcpp::Node::SharedPtr probe;
    rclcpp::Publisher<Array>::SharedPtr input;
    rclcpp::Subscription<Array>::SharedPtr output;
    std::vector<double> received;
    std::unique_ptr<rclcpp::executors::SingleThreadedExecutor> executor;

    void SetUp() override {
        rclcpp::init(0, nullptr);
        auto options = rclcpp::NodeOptions().arguments({"--ros-args", "-r", "__ns:=/lab4_filter_test"});
        node = std::make_shared<FilterNode>(options);
        probe = std::make_shared<rclcpp::Node>("probe", "/lab4_filter_test");
        input = probe->create_publisher<Array>("raw_data", 10);
        output = probe->create_subscription<Array>("filtered_data", 10,
            [this](Array::ConstSharedPtr msg) { received = msg->data; });
        executor = std::make_unique<rclcpp::executors::SingleThreadedExecutor>();
        executor->add_node(node);
        executor->add_node(probe);
    }
    void TearDown() override {
        executor.reset();
        output.reset(); input.reset(); probe.reset(); node.reset();
        rclcpp::shutdown();
    }
    template<class Predicate>
    bool waitFor(Predicate ready) {
        const auto deadline = std::chrono::steady_clock::now() + 8s;
        while (std::chrono::steady_clock::now() < deadline) {
            executor->spin_some();
            if (ready()) return true;
            std::this_thread::sleep_for(10ms);
        }
        return ready();
    }
};

TEST_F(FilterNodeTest, PublishesFilteredData) {
    ASSERT_TRUE(waitFor([&] { return input->get_subscription_count() > 0 && output->get_publisher_count() > 0; }));
    Array message;
    message.data = {0.0, 10.0, 0.0};
    input->publish(message);
    ASSERT_TRUE(waitFor([&] { return !received.empty(); }));
    ASSERT_EQ(received.size(), 3u);
    EXPECT_NEAR(received[0], 0.0, 1e-9);
    EXPECT_NEAR(received[1], 5.0, 1e-9);
    EXPECT_NEAR(received[2], 2.5, 1e-9);
}
