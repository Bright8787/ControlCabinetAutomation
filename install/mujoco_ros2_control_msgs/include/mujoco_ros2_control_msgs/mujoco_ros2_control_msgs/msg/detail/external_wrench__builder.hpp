// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from mujoco_ros2_control_msgs:msg/ExternalWrench.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__BUILDER_HPP_
#define MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "mujoco_ros2_control_msgs/msg/detail/external_wrench__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace mujoco_ros2_control_msgs
{

namespace msg
{

namespace builder
{

class Init_ExternalWrench_ramp_down_duration
{
public:
  explicit Init_ExternalWrench_ramp_down_duration(::mujoco_ros2_control_msgs::msg::ExternalWrench & msg)
  : msg_(msg)
  {}
  ::mujoco_ros2_control_msgs::msg::ExternalWrench ramp_down_duration(::mujoco_ros2_control_msgs::msg::ExternalWrench::_ramp_down_duration_type arg)
  {
    msg_.ramp_down_duration = std::move(arg);
    return std::move(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::msg::ExternalWrench msg_;
};

class Init_ExternalWrench_duration
{
public:
  explicit Init_ExternalWrench_duration(::mujoco_ros2_control_msgs::msg::ExternalWrench & msg)
  : msg_(msg)
  {}
  Init_ExternalWrench_ramp_down_duration duration(::mujoco_ros2_control_msgs::msg::ExternalWrench::_duration_type arg)
  {
    msg_.duration = std::move(arg);
    return Init_ExternalWrench_ramp_down_duration(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::msg::ExternalWrench msg_;
};

class Init_ExternalWrench_application_point
{
public:
  explicit Init_ExternalWrench_application_point(::mujoco_ros2_control_msgs::msg::ExternalWrench & msg)
  : msg_(msg)
  {}
  Init_ExternalWrench_duration application_point(::mujoco_ros2_control_msgs::msg::ExternalWrench::_application_point_type arg)
  {
    msg_.application_point = std::move(arg);
    return Init_ExternalWrench_duration(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::msg::ExternalWrench msg_;
};

class Init_ExternalWrench_wrench
{
public:
  explicit Init_ExternalWrench_wrench(::mujoco_ros2_control_msgs::msg::ExternalWrench & msg)
  : msg_(msg)
  {}
  Init_ExternalWrench_application_point wrench(::mujoco_ros2_control_msgs::msg::ExternalWrench::_wrench_type arg)
  {
    msg_.wrench = std::move(arg);
    return Init_ExternalWrench_application_point(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::msg::ExternalWrench msg_;
};

class Init_ExternalWrench_header
{
public:
  Init_ExternalWrench_header()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_ExternalWrench_wrench header(::mujoco_ros2_control_msgs::msg::ExternalWrench::_header_type arg)
  {
    msg_.header = std::move(arg);
    return Init_ExternalWrench_wrench(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::msg::ExternalWrench msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::mujoco_ros2_control_msgs::msg::ExternalWrench>()
{
  return mujoco_ros2_control_msgs::msg::builder::Init_ExternalWrench_header();
}

}  // namespace mujoco_ros2_control_msgs

#endif  // MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__BUILDER_HPP_
