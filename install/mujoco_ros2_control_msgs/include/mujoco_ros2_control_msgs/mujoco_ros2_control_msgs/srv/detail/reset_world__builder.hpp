// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from mujoco_ros2_control_msgs:srv/ResetWorld.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__RESET_WORLD__BUILDER_HPP_
#define MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__RESET_WORLD__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "mujoco_ros2_control_msgs/srv/detail/reset_world__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace mujoco_ros2_control_msgs
{

namespace srv
{

namespace builder
{

class Init_ResetWorld_Request_keyframe
{
public:
  Init_ResetWorld_Request_keyframe()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  ::mujoco_ros2_control_msgs::srv::ResetWorld_Request keyframe(::mujoco_ros2_control_msgs::srv::ResetWorld_Request::_keyframe_type arg)
  {
    msg_.keyframe = std::move(arg);
    return std::move(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::srv::ResetWorld_Request msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::mujoco_ros2_control_msgs::srv::ResetWorld_Request>()
{
  return mujoco_ros2_control_msgs::srv::builder::Init_ResetWorld_Request_keyframe();
}

}  // namespace mujoco_ros2_control_msgs


namespace mujoco_ros2_control_msgs
{

namespace srv
{

namespace builder
{

class Init_ResetWorld_Response_message
{
public:
  explicit Init_ResetWorld_Response_message(::mujoco_ros2_control_msgs::srv::ResetWorld_Response & msg)
  : msg_(msg)
  {}
  ::mujoco_ros2_control_msgs::srv::ResetWorld_Response message(::mujoco_ros2_control_msgs::srv::ResetWorld_Response::_message_type arg)
  {
    msg_.message = std::move(arg);
    return std::move(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::srv::ResetWorld_Response msg_;
};

class Init_ResetWorld_Response_success
{
public:
  Init_ResetWorld_Response_success()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_ResetWorld_Response_message success(::mujoco_ros2_control_msgs::srv::ResetWorld_Response::_success_type arg)
  {
    msg_.success = std::move(arg);
    return Init_ResetWorld_Response_message(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::srv::ResetWorld_Response msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::mujoco_ros2_control_msgs::srv::ResetWorld_Response>()
{
  return mujoco_ros2_control_msgs::srv::builder::Init_ResetWorld_Response_success();
}

}  // namespace mujoco_ros2_control_msgs

#endif  // MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__RESET_WORLD__BUILDER_HPP_
