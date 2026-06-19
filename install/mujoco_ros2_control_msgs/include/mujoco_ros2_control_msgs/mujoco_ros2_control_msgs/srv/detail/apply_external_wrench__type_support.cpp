// generated from rosidl_typesupport_introspection_cpp/resource/idl__type_support.cpp.em
// with input from mujoco_ros2_control_msgs:srv/ApplyExternalWrench.idl
// generated code does not contain a copyright notice

#include "array"
#include "cstddef"
#include "string"
#include "vector"
#include "rosidl_runtime_c/message_type_support_struct.h"
#include "rosidl_typesupport_cpp/message_type_support.hpp"
#include "rosidl_typesupport_interface/macros.h"
#include "mujoco_ros2_control_msgs/srv/detail/apply_external_wrench__struct.hpp"
#include "rosidl_typesupport_introspection_cpp/field_types.hpp"
#include "rosidl_typesupport_introspection_cpp/identifier.hpp"
#include "rosidl_typesupport_introspection_cpp/message_introspection.hpp"
#include "rosidl_typesupport_introspection_cpp/message_type_support_decl.hpp"
#include "rosidl_typesupport_introspection_cpp/visibility_control.h"

namespace mujoco_ros2_control_msgs
{

namespace srv
{

namespace rosidl_typesupport_introspection_cpp
{

void ApplyExternalWrench_Request_init_function(
  void * message_memory, rosidl_runtime_cpp::MessageInitialization _init)
{
  new (message_memory) mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request(_init);
}

void ApplyExternalWrench_Request_fini_function(void * message_memory)
{
  auto typed_message = static_cast<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request *>(message_memory);
  typed_message->~ApplyExternalWrench_Request();
}

static const ::rosidl_typesupport_introspection_cpp::MessageMember ApplyExternalWrench_Request_message_member_array[1] = {
  {
    "wrenches",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    ::rosidl_typesupport_introspection_cpp::get_message_type_support_handle<mujoco_ros2_control_msgs::msg::ExternalWrenchArray>(),  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request, wrenches),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr,  // fetch(index, &value) function pointer
    nullptr,  // assign(index, value) function pointer
    nullptr  // resize(index) function pointer
  }
};

static const ::rosidl_typesupport_introspection_cpp::MessageMembers ApplyExternalWrench_Request_message_members = {
  "mujoco_ros2_control_msgs::srv",  // message namespace
  "ApplyExternalWrench_Request",  // message name
  1,  // number of fields
  sizeof(mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request),
  ApplyExternalWrench_Request_message_member_array,  // message members
  ApplyExternalWrench_Request_init_function,  // function to initialize message memory (memory has to be allocated)
  ApplyExternalWrench_Request_fini_function  // function to terminate message instance (will not free memory)
};

static const rosidl_message_type_support_t ApplyExternalWrench_Request_message_type_support_handle = {
  ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  &ApplyExternalWrench_Request_message_members,
  get_message_typesupport_handle_function,
};

}  // namespace rosidl_typesupport_introspection_cpp

}  // namespace srv

}  // namespace mujoco_ros2_control_msgs


namespace rosidl_typesupport_introspection_cpp
{

template<>
ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
get_message_type_support_handle<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request>()
{
  return &::mujoco_ros2_control_msgs::srv::rosidl_typesupport_introspection_cpp::ApplyExternalWrench_Request_message_type_support_handle;
}

}  // namespace rosidl_typesupport_introspection_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, mujoco_ros2_control_msgs, srv, ApplyExternalWrench_Request)() {
  return &::mujoco_ros2_control_msgs::srv::rosidl_typesupport_introspection_cpp::ApplyExternalWrench_Request_message_type_support_handle;
}

#ifdef __cplusplus
}
#endif

// already included above
// #include "array"
// already included above
// #include "cstddef"
// already included above
// #include "string"
// already included above
// #include "vector"
// already included above
// #include "rosidl_runtime_c/message_type_support_struct.h"
// already included above
// #include "rosidl_typesupport_cpp/message_type_support.hpp"
// already included above
// #include "rosidl_typesupport_interface/macros.h"
// already included above
// #include "mujoco_ros2_control_msgs/srv/detail/apply_external_wrench__struct.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/field_types.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/identifier.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/message_introspection.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/message_type_support_decl.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/visibility_control.h"

namespace mujoco_ros2_control_msgs
{

namespace srv
{

namespace rosidl_typesupport_introspection_cpp
{

void ApplyExternalWrench_Response_init_function(
  void * message_memory, rosidl_runtime_cpp::MessageInitialization _init)
{
  new (message_memory) mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response(_init);
}

void ApplyExternalWrench_Response_fini_function(void * message_memory)
{
  auto typed_message = static_cast<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response *>(message_memory);
  typed_message->~ApplyExternalWrench_Response();
}

static const ::rosidl_typesupport_introspection_cpp::MessageMember ApplyExternalWrench_Response_message_member_array[2] = {
  {
    "success",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_BOOLEAN,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response, success),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr,  // fetch(index, &value) function pointer
    nullptr,  // assign(index, value) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "message",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_STRING,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response, message),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr,  // fetch(index, &value) function pointer
    nullptr,  // assign(index, value) function pointer
    nullptr  // resize(index) function pointer
  }
};

static const ::rosidl_typesupport_introspection_cpp::MessageMembers ApplyExternalWrench_Response_message_members = {
  "mujoco_ros2_control_msgs::srv",  // message namespace
  "ApplyExternalWrench_Response",  // message name
  2,  // number of fields
  sizeof(mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response),
  ApplyExternalWrench_Response_message_member_array,  // message members
  ApplyExternalWrench_Response_init_function,  // function to initialize message memory (memory has to be allocated)
  ApplyExternalWrench_Response_fini_function  // function to terminate message instance (will not free memory)
};

static const rosidl_message_type_support_t ApplyExternalWrench_Response_message_type_support_handle = {
  ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  &ApplyExternalWrench_Response_message_members,
  get_message_typesupport_handle_function,
};

}  // namespace rosidl_typesupport_introspection_cpp

}  // namespace srv

}  // namespace mujoco_ros2_control_msgs


namespace rosidl_typesupport_introspection_cpp
{

template<>
ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
get_message_type_support_handle<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response>()
{
  return &::mujoco_ros2_control_msgs::srv::rosidl_typesupport_introspection_cpp::ApplyExternalWrench_Response_message_type_support_handle;
}

}  // namespace rosidl_typesupport_introspection_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, mujoco_ros2_control_msgs, srv, ApplyExternalWrench_Response)() {
  return &::mujoco_ros2_control_msgs::srv::rosidl_typesupport_introspection_cpp::ApplyExternalWrench_Response_message_type_support_handle;
}

#ifdef __cplusplus
}
#endif

#include "rosidl_runtime_c/service_type_support_struct.h"
// already included above
// #include "rosidl_typesupport_cpp/message_type_support.hpp"
#include "rosidl_typesupport_cpp/service_type_support.hpp"
// already included above
// #include "rosidl_typesupport_interface/macros.h"
// already included above
// #include "rosidl_typesupport_introspection_cpp/visibility_control.h"
// already included above
// #include "mujoco_ros2_control_msgs/srv/detail/apply_external_wrench__struct.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/identifier.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/message_type_support_decl.hpp"
#include "rosidl_typesupport_introspection_cpp/service_introspection.hpp"
#include "rosidl_typesupport_introspection_cpp/service_type_support_decl.hpp"

namespace mujoco_ros2_control_msgs
{

namespace srv
{

namespace rosidl_typesupport_introspection_cpp
{

// this is intentionally not const to allow initialization later to prevent an initialization race
static ::rosidl_typesupport_introspection_cpp::ServiceMembers ApplyExternalWrench_service_members = {
  "mujoco_ros2_control_msgs::srv",  // service namespace
  "ApplyExternalWrench",  // service name
  // these two fields are initialized below on the first access
  // see get_service_type_support_handle<mujoco_ros2_control_msgs::srv::ApplyExternalWrench>()
  nullptr,  // request message
  nullptr  // response message
};

static const rosidl_service_type_support_t ApplyExternalWrench_service_type_support_handle = {
  ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  &ApplyExternalWrench_service_members,
  get_service_typesupport_handle_function,
};

}  // namespace rosidl_typesupport_introspection_cpp

}  // namespace srv

}  // namespace mujoco_ros2_control_msgs


namespace rosidl_typesupport_introspection_cpp
{

template<>
ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_service_type_support_t *
get_service_type_support_handle<mujoco_ros2_control_msgs::srv::ApplyExternalWrench>()
{
  // get a handle to the value to be returned
  auto service_type_support =
    &::mujoco_ros2_control_msgs::srv::rosidl_typesupport_introspection_cpp::ApplyExternalWrench_service_type_support_handle;
  // get a non-const and properly typed version of the data void *
  auto service_members = const_cast<::rosidl_typesupport_introspection_cpp::ServiceMembers *>(
    static_cast<const ::rosidl_typesupport_introspection_cpp::ServiceMembers *>(
      service_type_support->data));
  // make sure that both the request_members_ and the response_members_ are initialized
  // if they are not, initialize them
  if (
    service_members->request_members_ == nullptr ||
    service_members->response_members_ == nullptr)
  {
    // initialize the request_members_ with the static function from the external library
    service_members->request_members_ = static_cast<
      const ::rosidl_typesupport_introspection_cpp::MessageMembers *
      >(
      ::rosidl_typesupport_introspection_cpp::get_message_type_support_handle<
        ::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request
      >()->data
      );
    // initialize the response_members_ with the static function from the external library
    service_members->response_members_ = static_cast<
      const ::rosidl_typesupport_introspection_cpp::MessageMembers *
      >(
      ::rosidl_typesupport_introspection_cpp::get_message_type_support_handle<
        ::mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response
      >()->data
      );
  }
  // finally return the properly initialized service_type_support handle
  return service_type_support;
}

}  // namespace rosidl_typesupport_introspection_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_service_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__SERVICE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, mujoco_ros2_control_msgs, srv, ApplyExternalWrench)() {
  return ::rosidl_typesupport_introspection_cpp::get_service_type_support_handle<mujoco_ros2_control_msgs::srv::ApplyExternalWrench>();
}

#ifdef __cplusplus
}
#endif
