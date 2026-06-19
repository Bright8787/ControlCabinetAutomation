// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from mujoco_ros2_control_msgs:msg/ExternalWrenchArray.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__TRAITS_HPP_
#define MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "mujoco_ros2_control_msgs/msg/detail/external_wrench_array__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

// Include directives for member types
// Member 'external_wrenches'
#include "mujoco_ros2_control_msgs/msg/detail/external_wrench__traits.hpp"

namespace mujoco_ros2_control_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const ExternalWrenchArray & msg,
  std::ostream & out)
{
  out << "{";
  // member: external_wrenches
  {
    if (msg.external_wrenches.size() == 0) {
      out << "external_wrenches: []";
    } else {
      out << "external_wrenches: [";
      size_t pending_items = msg.external_wrenches.size();
      for (auto item : msg.external_wrenches) {
        to_flow_style_yaml(item, out);
        if (--pending_items > 0) {
          out << ", ";
        }
      }
      out << "]";
    }
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const ExternalWrenchArray & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: external_wrenches
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.external_wrenches.size() == 0) {
      out << "external_wrenches: []\n";
    } else {
      out << "external_wrenches:\n";
      for (auto item : msg.external_wrenches) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "-\n";
        to_block_style_yaml(item, out, indentation + 2);
      }
    }
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const ExternalWrenchArray & msg, bool use_flow_style = false)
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
  const mujoco_ros2_control_msgs::msg::ExternalWrenchArray & msg,
  std::ostream & out, size_t indentation = 0)
{
  mujoco_ros2_control_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use mujoco_ros2_control_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const mujoco_ros2_control_msgs::msg::ExternalWrenchArray & msg)
{
  return mujoco_ros2_control_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<mujoco_ros2_control_msgs::msg::ExternalWrenchArray>()
{
  return "mujoco_ros2_control_msgs::msg::ExternalWrenchArray";
}

template<>
inline const char * name<mujoco_ros2_control_msgs::msg::ExternalWrenchArray>()
{
  return "mujoco_ros2_control_msgs/msg/ExternalWrenchArray";
}

template<>
struct has_fixed_size<mujoco_ros2_control_msgs::msg::ExternalWrenchArray>
  : std::integral_constant<bool, false> {};

template<>
struct has_bounded_size<mujoco_ros2_control_msgs::msg::ExternalWrenchArray>
  : std::integral_constant<bool, false> {};

template<>
struct is_message<mujoco_ros2_control_msgs::msg::ExternalWrenchArray>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__TRAITS_HPP_
