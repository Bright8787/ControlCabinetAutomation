// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from mujoco_ros2_control_msgs:msg/ExternalWrenchArray.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__BUILDER_HPP_
#define MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "mujoco_ros2_control_msgs/msg/detail/external_wrench_array__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace mujoco_ros2_control_msgs
{

namespace msg
{

namespace builder
{

class Init_ExternalWrenchArray_external_wrenches
{
public:
  Init_ExternalWrenchArray_external_wrenches()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  ::mujoco_ros2_control_msgs::msg::ExternalWrenchArray external_wrenches(::mujoco_ros2_control_msgs::msg::ExternalWrenchArray::_external_wrenches_type arg)
  {
    msg_.external_wrenches = std::move(arg);
    return std::move(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::msg::ExternalWrenchArray msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::mujoco_ros2_control_msgs::msg::ExternalWrenchArray>()
{
  return mujoco_ros2_control_msgs::msg::builder::Init_ExternalWrenchArray_external_wrenches();
}

}  // namespace mujoco_ros2_control_msgs

#endif  // MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__BUILDER_HPP_
