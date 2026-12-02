#pragma once
#include "lab4_testing/low_pass_filter.hpp"
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>

class FilterNode : public rclcpp::Node {
public:
    explicit FilterNode(const rclcpp::NodeOptions& options = rclcpp::NodeOptions());
private:
    using Array = std_msgs::msg::Float64MultiArray;
    LowPassFilter filter_;
    rclcpp::Publisher<Array>::SharedPtr publisher_;
    rclcpp::Subscription<Array>::SharedPtr subscription_;
};
