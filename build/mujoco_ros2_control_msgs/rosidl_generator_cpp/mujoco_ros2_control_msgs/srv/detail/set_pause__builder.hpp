// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from mujoco_ros2_control_msgs:srv/SetPause.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__SET_PAUSE__BUILDER_HPP_
#define MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__SET_PAUSE__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "mujoco_ros2_control_msgs/srv/detail/set_pause__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace mujoco_ros2_control_msgs
{

namespace srv
{

namespace builder
{

class Init_SetPause_Request_paused
{
public:
  Init_SetPause_Request_paused()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  ::mujoco_ros2_control_msgs::srv::SetPause_Request paused(::mujoco_ros2_control_msgs::srv::SetPause_Request::_paused_type arg)
  {
    msg_.paused = std::move(arg);
    return std::move(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::srv::SetPause_Request msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::mujoco_ros2_control_msgs::srv::SetPause_Request>()
{
  return mujoco_ros2_control_msgs::srv::builder::Init_SetPause_Request_paused();
}

}  // namespace mujoco_ros2_control_msgs


namespace mujoco_ros2_control_msgs
{

namespace srv
{

namespace builder
{

class Init_SetPause_Response_message
{
public:
  explicit Init_SetPause_Response_message(::mujoco_ros2_control_msgs::srv::SetPause_Response & msg)
  : msg_(msg)
  {}
  ::mujoco_ros2_control_msgs::srv::SetPause_Response message(::mujoco_ros2_control_msgs::srv::SetPause_Response::_message_type arg)
  {
    msg_.message = std::move(arg);
    return std::move(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::srv::SetPause_Response msg_;
};

class Init_SetPause_Response_success
{
public:
  Init_SetPause_Response_success()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_SetPause_Response_message success(::mujoco_ros2_control_msgs::srv::SetPause_Response::_success_type arg)
  {
    msg_.success = std::move(arg);
    return Init_SetPause_Response_message(msg_);
  }

private:
  ::mujoco_ros2_control_msgs::srv::SetPause_Response msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::mujoco_ros2_control_msgs::srv::SetPause_Response>()
{
  return mujoco_ros2_control_msgs::srv::builder::Init_SetPause_Response_success();
}

}  // namespace mujoco_ros2_control_msgs

#endif  // MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__SET_PAUSE__BUILDER_HPP_
