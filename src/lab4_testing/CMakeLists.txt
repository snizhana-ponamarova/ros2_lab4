cmake_minimum_required(VERSION 3.20)
project(lab4_testing)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)

function(configure_node target)
  target_include_directories(${target} PRIVATE include)
  target_link_libraries(${target} rclcpp::rclcpp ${std_msgs_TARGETS} ${std_srvs_TARGETS})
endfunction()

add_executable(filter_node src/filter_main.cpp src/filter_node.cpp)
configure_node(filter_node)
add_executable(battery_node src/battery_main.cpp src/battery_monitor.cpp)
configure_node(battery_node)
install(TARGETS filter_node battery_node DESTINATION lib/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  find_package(ament_cmake_gmock REQUIRED)
  find_package(rtest REQUIRED)

  ament_add_gtest(test_filter test/test_filter.cpp src/filter_node.cpp
    ENV ROS_DOMAIN_ID=41 TIMEOUT 60)
  if(TARGET test_filter)
    configure_node(test_filter)
  endif()

  ament_add_gmock(test_hardware test/test_hardware.cpp src/battery_monitor.cpp
    ENV ROS_DOMAIN_ID=42 TIMEOUT 60)
  if(TARGET test_hardware)
    configure_node(test_hardware)
  endif()

  add_executable(test_battery test/test_battery.cpp src/battery_monitor.cpp)
  target_link_libraries(test_battery
    rtest::publisher_mock rtest::subscription_mock
    rtest::timer_mock rtest::service_mock)
  configure_node(test_battery)
  ament_add_gmock_test(test_battery ENV ROS_DOMAIN_ID=43 TIMEOUT 60)
endif()

ament_package()
