// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from mujoco_ros2_control_msgs:srv/ApplyExternalWrench.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__APPLY_EXTERNAL_WRENCH__BUILDER_HPP_
#define MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__APPLY_EXTERNAL_WRENCH__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "mujoco_ros2_control_msgs/srv/detail/apply_external_wrench__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace mujoco_ros2_control_msgs
{

namespace srv
{

namespace builder
{

class Init_ApplyExternalWrench_Request_wrenches
{
public:
  Init_ApplyExternalWrench_Request_wrenches()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  ::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request wrenches(::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request::_wrenches_type arg)
  {
    msg_.wrenches = std::move(arg);
    return std::move(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request>()
{
  return mujoco_ros2_control_msgs::srv::builder::Init_ApplyExternalWrench_Request_wrenches();
}

}  // namespace mujoco_ros2_control_msgs


namespace mujoco_ros2_control_msgs
{

namespace srv
{

namespace builder
{

class Init_ApplyExternalWrench_Response_message
{
public:
  explicit Init_ApplyExternalWrench_Response_message(::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response & msg)
  : msg_(msg)
  {}
  ::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response message(::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response::_message_type arg)
  {
    msg_.message = std::move(arg);
    return std::move(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response msg_;
};

class Init_ApplyExternalWrench_Response_success
{
public:
  Init_ApplyExternalWrench_Response_success()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_ApplyExternalWrench_Response_message success(::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response::_success_type arg)
  {
    msg_.success = std::move(arg);
    return Init_ApplyExternalWrench_Response_message(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response>()
{
  return mujoco_ros2_control_msgs::srv::builder::Init_ApplyExternalWrench_Response_success();
}

}  // namespace mujoco_ros2_control_msgs

#endif  // MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__APPLY_EXTERNAL_WRENCH__BUILDER_HPP_
