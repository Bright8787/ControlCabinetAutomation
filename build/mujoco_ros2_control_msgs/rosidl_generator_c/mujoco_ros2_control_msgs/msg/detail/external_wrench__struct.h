// NOLINT: This file starts with a BOM since it contain non-ASCII characters
// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from mujoco_ros2_control_msgs:msg/ExternalWrench.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__STRUCT_H_
#define MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

// Include directives for member types
// Member 'header'
#include "std_msgs/msg/detail/header__struct.h"
// Member 'wrench'
#include "geometry_msgs/msg/detail/wrench_stamped__struct.h"
// Member 'application_point'
#include "geometry_msgs/msg/detail/point__struct.h"
// Member 'duration'
// Member 'ramp_down_duration'
#include "builtin_interfaces/msg/detail/duration__struct.h"

/// Struct defined in msg/ExternalWrench in the package mujoco_ros2_control_msgs.
/**
  * Apply an external wrench to a named body/link in the MuJoCo simulation
  * for a given duration.
 */
typedef struct mujoco_ros2_control_msgs__msg__ExternalWrench
{
  /// Standard ROS header (stamp, frame_id)
  std_msgs__msg__Header header;
  /// Wrench expressed in the world frame.
  ///   frame_id should be the name of the link/body the wrench is applied to (must match the MJCF body name).
  ///   force  [N]   – linear force  (x, y, z)
  ///   torque [N·m] – angular moment (x, y, z)
  geometry_msgs__msg__WrenchStamped wrench;
  /// Point of force application expressed in the body's local frame
  /// (relative to the body frame origin, in metres).
  /// A zero vector applies the force at the body frame origin.
  geometry_msgs__msg__Point application_point;
  /// How long the wrench remains active.
  /// A zero duration applies the wrench for a single simulation step.
  builtin_interfaces__msg__Duration duration;
  /// Optional ramp-down window at the end of the duration over which the wrench
  /// magnitude is linearly scaled from 1.0 to 0.0.  Must be <= duration.
  /// A zero value (default) produces the original abrupt cut-off behaviour.
  builtin_interfaces__msg__Duration ramp_down_duration;
} mujoco_ros2_control_msgs__msg__ExternalWrench;

// Struct for a sequence of mujoco_ros2_control_msgs__msg__ExternalWrench.
typedef struct mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence
{
  mujoco_ros2_control_msgs__msg__ExternalWrench * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__STRUCT_H_
