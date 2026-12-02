#include "lab4_testing/filter_node.hpp"

FilterNode::FilterNode(const rclcpp::NodeOptions& options)
    : rclcpp::Node("filter_node", options), filter_(0.5) {
    publisher_ = create_publisher<Array>("filtered_data", 10);
    subscription_ = create_subscription<Array>("raw_data", 10,
        [this](Array::UniquePtr msg) {
            Array result;
            result.data = filter_.apply(msg->data);
            publisher_->publish(result);
            RCLCPP_INFO(get_logger(), "Filtered %zu samples", result.data.size());
        });
}
