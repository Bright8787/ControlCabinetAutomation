// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from mujoco_ros2_control_msgs:srv/ApplyExternalWrench.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__APPLY_EXTERNAL_WRENCH__STRUCT_H_
#define MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__APPLY_EXTERNAL_WRENCH__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

// Include directives for member types
// Member 'wrenches'
#include "mujoco_ros2_control_msgs/msg/detail/external_wrench_array__struct.h"

/// Struct defined in srv/ApplyExternalWrench in the package mujoco_ros2_control_msgs.
typedef struct mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request
{
  /// Array of wrenches to apply simultaneously.
  mujoco_ros2_control_msgs__msg__ExternalWrenchArray wrenches;
} mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request;

// Struct for a sequence of mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request.
typedef struct mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request__Sequence
{
  mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request__Sequence;


// Constants defined in the message

// Include directives for member types
// Member 'message'
#include "rosidl_runtime_c/string.h"

/// Struct defined in srv/ApplyExternalWrench in the package mujoco_ros2_control_msgs.
typedef struct mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response
{
  /// True if all wrenches were accepted and scheduled.
  bool success;
  /// Human-readable status message (e.g. error description when success is false).
  rosidl_runtime_c__String message;
} mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response;

// Struct for a sequence of mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response.
typedef struct mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response__Sequence
{
  mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__APPLY_EXTERNAL_WRENCH__STRUCT_H_
