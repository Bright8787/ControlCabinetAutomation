// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from mujoco_ros2_control_msgs:srv/ResetWorld.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__RESET_WORLD__TRAITS_HPP_
#define MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__RESET_WORLD__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "mujoco_ros2_control_msgs/srv/detail/reset_world__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

namespace mujoco_ros2_control_msgs
{

namespace srv
{

inline void to_flow_style_yaml(
  const ResetWorld_Request & msg,
  std::ostream & out)
{
  out << "{";
  // member: keyframe
  {
    out << "keyframe: ";
    rosidl_generator_traits::value_to_yaml(msg.keyframe, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const ResetWorld_Request & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: keyframe
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "keyframe: ";
    rosidl_generator_traits::value_to_yaml(msg.keyframe, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const ResetWorld_Request & msg, bool use_flow_style = false)
{
  std::ostringstream out;
  if (use_flow_style) {
    to_flow_style_yaml(msg, out);
  } else {
    to_block_style_yaml(msg, out);
  }
  return out.str();
}

}  // namespace srv

}  // namespace mujoco_ros2_control_msgs

namespace rosidl_generator_traits
{

[[deprecated("use mujoco_ros2_control_msgs::srv::to_block_style_yaml() instead")]]
inline void to_yaml(
  const mujoco_ros2_control_msgs::srv::ResetWorld_Request & msg,
  std::ostream & out, size_t indentation = 0)
{
  mujoco_ros2_control_msgs::srv::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use mujoco_ros2_control_msgs::srv::to_yaml() instead")]]
inline std::string to_yaml(const mujoco_ros2_control_msgs::srv::ResetWorld_Request & msg)
{
  return mujoco_ros2_control_msgs::srv::to_yaml(msg);
}

template<>
inline const char * data_type<mujoco_ros2_control_msgs::srv::ResetWorld_Request>()
{
  return "mujoco_ros2_control_msgs::srv::ResetWorld_Request";
}

template<>
inline const char * name<mujoco_ros2_control_msgs::srv::ResetWorld_Request>()
{
  return "mujoco_ros2_control_msgs/srv/ResetWorld_Request";
}

template<>
struct has_fixed_size<mujoco_ros2_control_msgs::srv::ResetWorld_Request>
  : std::integral_constant<bool, false> {};

template<>
struct has_bounded_size<mujoco_ros2_control_msgs::srv::ResetWorld_Request>
  : std::integral_constant<bool, false> {};

template<>
struct is_message<mujoco_ros2_control_msgs::srv::ResetWorld_Request>
  : std::true_type {};

}  // namespace rosidl_generator_traits

namespace mujoco_ros2_control_msgs
{

namespace srv
{

inline void to_flow_style_yaml(
  const ResetWorld_Response & msg,
  std::ostream & out)
{
  out << "{";
  // member: success
  {
    out << "success: ";
    rosidl_generator_traits::value_to_yaml(msg.success, out);
    out << ", ";
  }

  // member: message
  {
    out << "message: ";
    rosidl_generator_traits::value_to_yaml(msg.message, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const ResetWorld_Response & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: success
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "success: ";
    rosidl_generator_traits::value_to_yaml(msg.success, out);
    out << "\n";
  }

  // member: message
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "message: ";
    rosidl_generator_traits::value_to_yaml(msg.message, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const ResetWorld_Response & msg, bool use_flow_style = false)
{
  std::ostringstream out;
  if (use_flow_style) {
    to_flow_style_yaml(msg, out);
  } else {
    to_block_style_yaml(msg, out);
  }
  return out.str();
}

}  // namespace srv

}  // namespace mujoco_ros2_control_msgs

namespace rosidl_generator_traits
{

[[deprecated("use mujoco_ros2_control_msgs::srv::to_block_style_yaml() instead")]]
inline void to_yaml(
  const mujoco_ros2_control_msgs::srv::ResetWorld_Response & msg,
  std::ostream & out, size_t indentation = 0)
{
  mujoco_ros2_control_msgs::srv::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use mujoco_ros2_control_msgs::srv::to_yaml() instead")]]
inline std::string to_yaml(const mujoco_ros2_control_msgs::srv::ResetWorld_Response & msg)
{
  return mujoco_ros2_control_msgs::srv::to_yaml(msg);
}

template<>
inline const char * data_type<mujoco_ros2_control_msgs::srv::ResetWorld_Response>()
{
  return "mujoco_ros2_control_msgs::srv::ResetWorld_Response";
}

template<>
inline const char * name<mujoco_ros2_control_msgs::srv::ResetWorld_Response>()
{
  return "mujoco_ros2_control_msgs/srv/ResetWorld_Response";
}

template<>
struct has_fixed_size<mujoco_ros2_control_msgs::srv::ResetWorld_Response>
  : std::integral_constant<bool, false> {};

template<>
struct has_bounded_size<mujoco_ros2_control_msgs::srv::ResetWorld_Response>
  : std::integral_constant<bool, false> {};

template<>
struct is_message<mujoco_ros2_control_msgs::srv::ResetWorld_Response>
  : std::true_type {};

}  // namespace rosidl_generator_traits

namespace rosidl_generator_traits
{

template<>
inline const char * data_type<mujoco_ros2_control_msgs::srv::ResetWorld>()
{
  return "mujoco_ros2_control_msgs::srv::ResetWorld";
}

template<>
inline const char * name<mujoco_ros2_control_msgs::srv::ResetWorld>()
{
  return "mujoco_ros2_control_msgs/srv/ResetWorld";
}

template<>
struct has_fixed_size<mujoco_ros2_control_msgs::srv::ResetWorld>
  : std::integral_constant<
    bool,
    has_fixed_size<mujoco_ros2_control_msgs::srv::ResetWorld_Request>::value &&
    has_fixed_size<mujoco_ros2_control_msgs::srv::ResetWorld_Response>::value
  >
{
};

template<>
struct has_bounded_size<mujoco_ros2_control_msgs::srv::ResetWorld>
  : std::integral_constant<
    bool,
    has_bounded_size<mujoco_ros2_control_msgs::srv::ResetWorld_Request>::value &&
    has_bounded_size<mujoco_ros2_control_msgs::srv::ResetWorld_Response>::value
  >
{
};

template<>
struct is_service<mujoco_ros2_control_msgs::srv::ResetWorld>
  : std::true_type
{
};

template<>
struct is_service_request<mujoco_ros2_control_msgs::srv::ResetWorld_Request>
  : std::true_type
{
};

template<>
struct is_service_response<mujoco_ros2_control_msgs::srv::ResetWorld_Response>
  : std::true_type
{
};

}  // namespace rosidl_generator_traits

#endif  // MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__RESET_WORLD__TRAITS_HPP_
