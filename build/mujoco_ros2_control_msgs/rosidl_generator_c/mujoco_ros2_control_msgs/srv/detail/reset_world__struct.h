// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from mujoco_ros2_control_msgs:srv/ResetWorld.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__RESET_WORLD__STRUCT_H_
#define MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__RESET_WORLD__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

// Include directives for member types
// Member 'keyframe'
#include "rosidl_runtime_c/string.h"

/// Struct defined in srv/ResetWorld in the package mujoco_ros2_control_msgs.
typedef struct mujoco_ros2_control_msgs__srv__ResetWorld_Request
{
  rosidl_runtime_c__String keyframe;
} mujoco_ros2_control_msgs__srv__ResetWorld_Request;

// Struct for a sequence of mujoco_ros2_control_msgs__srv__ResetWorld_Request.
typedef struct mujoco_ros2_control_msgs__srv__ResetWorld_Request__Sequence
{
  mujoco_ros2_control_msgs__srv__ResetWorld_Request * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} mujoco_ros2_control_msgs__srv__ResetWorld_Request__Sequence;


// Constants defined in the message

// Include directives for member types
// Member 'message'
// already included above
// #include "rosidl_runtime_c/string.h"

/// Struct defined in srv/ResetWorld in the package mujoco_ros2_control_msgs.
typedef struct mujoco_ros2_control_msgs__srv__ResetWorld_Response
{
  bool success;
  rosidl_runtime_c__String message;
} mujoco_ros2_control_msgs__srv__ResetWorld_Response;

// Struct for a sequence of mujoco_ros2_control_msgs__srv__ResetWorld_Response.
typedef struct mujoco_ros2_control_msgs__srv__ResetWorld_Response__Sequence
{
  mujoco_ros2_control_msgs__srv__ResetWorld_Response * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} mujoco_ros2_control_msgs__srv__ResetWorld_Response__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__RESET_WORLD__STRUCT_H_
