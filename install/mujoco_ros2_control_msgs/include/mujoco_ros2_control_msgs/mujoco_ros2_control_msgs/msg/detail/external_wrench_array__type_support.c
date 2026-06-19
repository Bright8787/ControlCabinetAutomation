// generated from rosidl_typesupport_introspection_c/resource/idl__type_support.c.em
// with input from mujoco_ros2_control_msgs:msg/ExternalWrenchArray.idl
// generated code does not contain a copyright notice

#include <stddef.h>
#include "mujoco_ros2_control_msgs/msg/detail/external_wrench_array__rosidl_typesupport_introspection_c.h"
#include "mujoco_ros2_control_msgs/msg/rosidl_typesupport_introspection_c__visibility_control.h"
#include "rosidl_typesupport_introspection_c/field_types.h"
#include "rosidl_typesupport_introspection_c/identifier.h"
#include "rosidl_typesupport_introspection_c/message_introspection.h"
#include "mujoco_ros2_control_msgs/msg/detail/external_wrench_array__functions.h"
#include "mujoco_ros2_control_msgs/msg/detail/external_wrench_array__struct.h"


// Include directives for member types
// Member `external_wrenches`
#include "mujoco_ros2_control_msgs/msg/external_wrench.h"
// Member `external_wrenches`
#include "mujoco_ros2_control_msgs/msg/detail/external_wrench__rosidl_typesupport_introspection_c.h"

#ifdef __cplusplus
extern "C"
{
#endif

void mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_init_function(
  void * message_memory, enum rosidl_runtime_c__message_initialization _init)
{
  // TODO(karsten1987): initializers are not yet implemented for typesupport c
  // see https://github.com/ros2/ros2/issues/397
  (void) _init;
  mujoco_ros2_control_msgs__msg__ExternalWrenchArray__init(message_memory);
}

void mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_fini_function(void * message_memory)
{
  mujoco_ros2_control_msgs__msg__ExternalWrenchArray__fini(message_memory);
}

size_t mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__size_function__ExternalWrenchArray__external_wrenches(
  const void * untyped_member)
{
  const mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * member =
    (const mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence *)(untyped_member);
  return member->size;
}

const void * mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__get_const_function__ExternalWrenchArray__external_wrenches(
  const void * untyped_member, size_t index)
{
  const mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * member =
    (const mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence *)(untyped_member);
  return &member->data[index];
}

void * mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__get_function__ExternalWrenchArray__external_wrenches(
  void * untyped_member, size_t index)
{
  mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * member =
    (mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence *)(untyped_member);
  return &member->data[index];
}

void mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__fetch_function__ExternalWrenchArray__external_wrenches(
  const void * untyped_member, size_t index, void * untyped_value)
{
  const mujoco_ros2_control_msgs__msg__ExternalWrench * item =
    ((const mujoco_ros2_control_msgs__msg__ExternalWrench *)
    mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__get_const_function__ExternalWrenchArray__external_wrenches(untyped_member, index));
  mujoco_ros2_control_msgs__msg__ExternalWrench * value =
    (mujoco_ros2_control_msgs__msg__ExternalWrench *)(untyped_value);
  *value = *item;
}

void mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__assign_function__ExternalWrenchArray__external_wrenches(
  void * untyped_member, size_t index, const void * untyped_value)
{
  mujoco_ros2_control_msgs__msg__ExternalWrench * item =
    ((mujoco_ros2_control_msgs__msg__ExternalWrench *)
    mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__get_function__ExternalWrenchArray__external_wrenches(untyped_member, index));
  const mujoco_ros2_control_msgs__msg__ExternalWrench * value =
    (const mujoco_ros2_control_msgs__msg__ExternalWrench *)(untyped_value);
  *item = *value;
}

bool mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__resize_function__ExternalWrenchArray__external_wrenches(
  void * untyped_member, size_t size)
{
  mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * member =
    (mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence *)(untyped_member);
  mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__fini(member);
  return mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__init(member, size);
}

static rosidl_typesupport_introspection_c__MessageMember mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_message_member_array[1] = {
  {
    "external_wrenches",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    NULL,  // members of sub message (initialized later)
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(mujoco_ros2_control_msgs__msg__ExternalWrenchArray, external_wrenches),  // bytes offset in struct
    NULL,  // default value
    mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__size_function__ExternalWrenchArray__external_wrenches,  // size() function pointer
    mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__get_const_function__ExternalWrenchArray__external_wrenches,  // get_const(index) function pointer
    mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__get_function__ExternalWrenchArray__external_wrenches,  // get(index) function pointer
    mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__fetch_function__ExternalWrenchArray__external_wrenches,  // fetch(index, &value) function pointer
    mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__assign_function__ExternalWrenchArray__external_wrenches,  // assign(index, value) function pointer
    mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__resize_function__ExternalWrenchArray__external_wrenches  // resize(index) function pointer
  }
};

static const rosidl_typesupport_introspection_c__MessageMembers mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_message_members = {
  "mujoco_ros2_control_msgs__msg",  // message namespace
  "ExternalWrenchArray",  // message name
  1,  // number of fields
  sizeof(mujoco_ros2_control_msgs__msg__ExternalWrenchArray),
  mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_message_member_array,  // message members
  mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_init_function,  // function to initialize message memory (memory has to be allocated)
  mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_fini_function  // function to terminate message instance (will not free memory)
};

// this is not const since it must be initialized on first access
// since C does not allow non-integral compile-time constants
static rosidl_message_type_support_t mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_message_type_support_handle = {
  0,
  &mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_message_members,
  get_message_typesupport_handle_function,
};

ROSIDL_TYPESUPPORT_INTROSPECTION_C_EXPORT_mujoco_ros2_control_msgs
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_c, mujoco_ros2_control_msgs, msg, ExternalWrenchArray)() {
  mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_message_member_array[0].members_ =
    ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_c, mujoco_ros2_control_msgs, msg, ExternalWrench)();
  if (!mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_message_type_support_handle.typesupport_identifier) {
    mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_message_type_support_handle.typesupport_identifier =
      rosidl_typesupport_introspection_c__identifier;
  }
  return &mujoco_ros2_control_msgs__msg__ExternalWrenchArray__rosidl_typesupport_introspection_c__ExternalWrenchArray_message_type_support_handle;
}
#ifdef __cplusplus
}
#endif
