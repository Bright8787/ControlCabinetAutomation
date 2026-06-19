// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from mujoco_ros2_control_msgs:msg/ExternalWrenchArray.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__STRUCT_H_
#define MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

// Include directives for member types
// Member 'external_wrenches'
#include "mujoco_ros2_control_msgs/msg/detail/external_wrench__struct.h"

/// Struct defined in msg/ExternalWrenchArray in the package mujoco_ros2_control_msgs.
/**
  * Array of external wrenches to apply simultaneously to one or more bodies
  * in the MuJoCo simulation.  Publish this message to apply multiple wrenches
  * in a single update cycle; each entry is processed independently.
 */
typedef struct mujoco_ros2_control_msgs__msg__ExternalWrenchArray
{
  /// List of wrenches to apply; see ExternalWrench.msg for per-entry fields.
  mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence external_wrenches;
} mujoco_ros2_control_msgs__msg__ExternalWrenchArray;

// Struct for a sequence of mujoco_ros2_control_msgs__msg__ExternalWrenchArray.
typedef struct mujoco_ros2_control_msgs__msg__ExternalWrenchArray__Sequence
{
  mujoco_ros2_control_msgs__msg__ExternalWrenchArray * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} mujoco_ros2_control_msgs__msg__ExternalWrenchArray__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__STRUCT_H_
