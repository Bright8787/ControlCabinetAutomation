// generated from rosidl_typesupport_introspection_cpp/resource/idl__type_support.cpp.em
// with input from mujoco_ros2_control_msgs:msg/ExternalWrenchArray.idl
// generated code does not contain a copyright notice

#include "array"
#include "cstddef"
#include "string"
#include "vector"
#include "rosidl_runtime_c/message_type_support_struct.h"
#include "rosidl_typesupport_cpp/message_type_support.hpp"
#include "rosidl_typesupport_interface/macros.h"
#include "mujoco_ros2_control_msgs/msg/detail/external_wrench_array__struct.hpp"
#include "rosidl_typesupport_introspection_cpp/field_types.hpp"
#include "rosidl_typesupport_introspection_cpp/identifier.hpp"
#include "rosidl_typesupport_introspection_cpp/message_introspection.hpp"
#include "rosidl_typesupport_introspection_cpp/message_type_support_decl.hpp"
#include "rosidl_typesupport_introspection_cpp/visibility_control.h"

namespace mujoco_ros2_control_msgs
{

namespace msg
{

namespace rosidl_typesupport_introspection_cpp
{

void ExternalWrenchArray_init_function(
  void * message_memory, rosidl_runtime_cpp::MessageInitialization _init)
{
  new (message_memory) mujoco_ros2_control_msgs::msg::ExternalWrenchArray(_init);
}

void ExternalWrenchArray_fini_function(void * message_memory)
{
  auto typed_message = static_cast<mujoco_ros2_control_msgs::msg::ExternalWrenchArray *>(message_memory);
  typed_message->~ExternalWrenchArray();
}

size_t size_function__ExternalWrenchArray__external_wrenches(const void * untyped_member)
{
  const auto * member = reinterpret_cast<const std::vector<mujoco_ros2_control_msgs::msg::ExternalWrench> *>(untyped_member);
  return member->size();
}

const void * get_const_function__ExternalWrenchArray__external_wrenches(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::vector<mujoco_ros2_control_msgs::msg::ExternalWrench> *>(untyped_member);
  return &member[index];
}

void * get_function__ExternalWrenchArray__external_wrenches(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::vector<mujoco_ros2_control_msgs::msg::ExternalWrench> *>(untyped_member);
  return &member[index];
}

void fetch_function__ExternalWrenchArray__external_wrenches(
  const void * untyped_member, size_t index, void * untyped_value)
{
  const auto & item = *reinterpret_cast<const mujoco_ros2_control_msgs::msg::ExternalWrench *>(
    get_const_function__ExternalWrenchArray__external_wrenches(untyped_member, index));
  auto & value = *reinterpret_cast<mujoco_ros2_control_msgs::msg::ExternalWrench *>(untyped_value);
  value = item;
}

void assign_function__ExternalWrenchArray__external_wrenches(
  void * untyped_member, size_t index, const void * untyped_value)
{
  auto & item = *reinterpret_cast<mujoco_ros2_control_msgs::msg::ExternalWrench *>(
    get_function__ExternalWrenchArray__external_wrenches(untyped_member, index));
  const auto & value = *reinterpret_cast<const mujoco_ros2_control_msgs::msg::ExternalWrench *>(untyped_value);
  item = value;
}

void resize_function__ExternalWrenchArray__external_wrenches(void * untyped_member, size_t size)
{
  auto * member =
    reinterpret_cast<std::vector<mujoco_ros2_control_msgs::msg::ExternalWrench> *>(untyped_member);
  member->resize(size);
}

static const ::rosidl_typesupport_introspection_cpp::MessageMember ExternalWrenchArray_message_member_array[1] = {
  {
    "external_wrenches",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    ::rosidl_typesupport_introspection_cpp::get_message_type_support_handle<mujoco_ros2_control_msgs::msg::ExternalWrench>(),  // members of sub message
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(mujoco_ros2_control_msgs::msg::ExternalWrenchArray, external_wrenches),  // bytes offset in struct
    nullptr,  // default value
    size_function__ExternalWrenchArray__external_wrenches,  // size() function pointer
    get_const_function__ExternalWrenchArray__external_wrenches,  // get_const(index) function pointer
    get_function__ExternalWrenchArray__external_wrenches,  // get(index) function pointer
    fetch_function__ExternalWrenchArray__external_wrenches,  // fetch(index, &value) function pointer
    assign_function__ExternalWrenchArray__external_wrenches,  // assign(index, value) function pointer
    resize_function__ExternalWrenchArray__external_wrenches  // resize(index) function pointer
  }
};

static const ::rosidl_typesupport_introspection_cpp::MessageMembers ExternalWrenchArray_message_members = {
  "mujoco_ros2_control_msgs::msg",  // message namespace
  "ExternalWrenchArray",  // message name
  1,  // number of fields
  sizeof(mujoco_ros2_control_msgs::msg::ExternalWrenchArray),
  ExternalWrenchArray_message_member_array,  // message members
  ExternalWrenchArray_init_function,  // function to initialize message memory (memory has to be allocated)
  ExternalWrenchArray_fini_function  // function to terminate message instance (will not free memory)
};

static const rosidl_message_type_support_t ExternalWrenchArray_message_type_support_handle = {
  ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  &ExternalWrenchArray_message_members,
  get_message_typesupport_handle_function,
};

}  // namespace rosidl_typesupport_introspection_cpp

}  // namespace msg

}  // namespace mujoco_ros2_control_msgs


namespace rosidl_typesupport_introspection_cpp
{

template<>
ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
get_message_type_support_handle<mujoco_ros2_control_msgs::msg::ExternalWrenchArray>()
{
  return &::mujoco_ros2_control_msgs::msg::rosidl_typesupport_introspection_cpp::ExternalWrenchArray_message_type_support_handle;
}

}  // namespace rosidl_typesupport_introspection_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, mujoco_ros2_control_msgs, msg, ExternalWrenchArray)() {
  return &::mujoco_ros2_control_msgs::msg::rosidl_typesupport_introspection_cpp::ExternalWrenchArray_message_type_support_handle;
}

#ifdef __cplusplus
}
#endif
