// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from mujoco_ros2_control_msgs:srv/StepSimulation.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__STEP_SIMULATION__STRUCT_H_
#define MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__STEP_SIMULATION__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Struct defined in srv/StepSimulation in the package mujoco_ros2_control_msgs.
typedef struct mujoco_ros2_control_msgs__srv__StepSimulation_Request
{
  uint32_t steps;
} mujoco_ros2_control_msgs__srv__StepSimulation_Request;

// Struct for a sequence of mujoco_ros2_control_msgs__srv__StepSimulation_Request.
typedef struct mujoco_ros2_control_msgs__srv__StepSimulation_Request__Sequence
{
  mujoco_ros2_control_msgs__srv__StepSimulation_Request * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} mujoco_ros2_control_msgs__srv__StepSimulation_Request__Sequence;


// Constants defined in the message

// Include directives for member types
// Member 'message'
#include "rosidl_runtime_c/string.h"

/// Struct defined in srv/StepSimulation in the package mujoco_ros2_control_msgs.
typedef struct mujoco_ros2_control_msgs__srv__StepSimulation_Response
{
  bool success;
  rosidl_runtime_c__String message;
} mujoco_ros2_control_msgs__srv__StepSimulation_Response;

// Struct for a sequence of mujoco_ros2_control_msgs__srv__StepSimulation_Response.
typedef struct mujoco_ros2_control_msgs__srv__StepSimulation_Response__Sequence
{
  mujoco_ros2_control_msgs__srv__StepSimulation_Response * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} mujoco_ros2_control_msgs__srv__StepSimulation_Response__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__STEP_SIMULATION__STRUCT_H_
