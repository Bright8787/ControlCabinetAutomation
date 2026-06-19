// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from mujoco_ros2_control_msgs:msg/ExternalWrench.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__TRAITS_HPP_
#define MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "mujoco_ros2_control_msgs/msg/detail/external_wrench__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

// Include directives for member types
// Member 'header'
#include "std_msgs/msg/detail/header__traits.hpp"
// Member 'wrench'
#include "geometry_msgs/msg/detail/wrench_stamped__traits.hpp"
// Member 'application_point'
#include "geometry_msgs/msg/detail/point__traits.hpp"
// Member 'duration'
// Member 'ramp_down_duration'
#include "builtin_interfaces/msg/detail/duration__traits.hpp"

namespace mujoco_ros2_control_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const ExternalWrench & msg,
  std::ostream & out)
{
  out << "{";
  // member: header
  {
    out << "header: ";
    to_flow_style_yaml(msg.header, out);
    out << ", ";
  }

  // member: wrench
  {
    out << "wrench: ";
    to_flow_style_yaml(msg.wrench, out);
    out << ", ";
  }

  // member: application_point
  {
    out << "application_point: ";
    to_flow_style_yaml(msg.application_point, out);
    out << ", ";
  }

  // member: duration
  {
    out << "duration: ";
    to_flow_style_yaml(msg.duration, out);
    out << ", ";
  }

  // member: ramp_down_duration
  {
    out << "ramp_down_duration: ";
    to_flow_style_yaml(msg.ramp_down_duration, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const ExternalWrench & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: header
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "header:\n";
    to_block_style_yaml(msg.header, out, indentation + 2);
  }

  // member: wrench
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "wrench:\n";
    to_block_style_yaml(msg.wrench, out, indentation + 2);
  }

  // member: application_point
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "application_point:\n";
    to_block_style_yaml(msg.application_point, out, indentation + 2);
  }

  // member: duration
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "duration:\n";
    to_block_style_yaml(msg.duration, out, indentation + 2);
  }

  // member: ramp_down_duration
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "ramp_down_duration:\n";
    to_block_style_yaml(msg.ramp_down_duration, out, indentation + 2);
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const ExternalWrench & msg, bool use_flow_style = false)
{
  std::ostringstream out;
  if (use_flow_style) {
    to_flow_style_yaml(msg, out);
  } else {
    to_block_style_yaml(msg, out);
  }
  return out.str();
}

}  // namespace msg

}  // namespace mujoco_ros2_control_msgs

namespace rosidl_generator_traits
{

[[deprecated("use mujoco_ros2_control_msgs::msg::to_block_style_yaml() instead")]]
inline void to_yaml(
  const mujoco_ros2_control_msgs::msg::ExternalWrench & msg,
  std::ostream & out, size_t indentation = 0)
{
  mujoco_ros2_control_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use mujoco_ros2_control_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const mujoco_ros2_control_msgs::msg::ExternalWrench & msg)
{
  return mujoco_ros2_control_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<mujoco_ros2_control_msgs::msg::ExternalWrench>()
{
  return "mujoco_ros2_control_msgs::msg::ExternalWrench";
}

template<>
inline const char * name<mujoco_ros2_control_msgs::msg::ExternalWrench>()
{
  return "mujoco_ros2_control_msgs/msg/ExternalWrench";
}

template<>
struct has_fixed_size<mujoco_ros2_control_msgs::msg::ExternalWrench>
  : std::integral_constant<bool, has_fixed_size<builtin_interfaces::msg::Duration>::value && has_fixed_size<geometry_msgs::msg::Point>::value && has_fixed_size<geometry_msgs::msg::WrenchStamped>::value && has_fixed_size<std_msgs::msg::Header>::value> {};

template<>
struct has_bounded_size<mujoco_ros2_control_msgs::msg::ExternalWrench>
  : std::integral_constant<bool, has_bounded_size<builtin_interfaces::msg::Duration>::value && has_bounded_size<geometry_msgs::msg::Point>::value && has_bounded_size<geometry_msgs::msg::WrenchStamped>::value && has_bounded_size<std_msgs::msg::Header>::value> {};

template<>
struct is_message<mujoco_ros2_control_msgs::msg::ExternalWrench>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__TRAITS_HPP_
