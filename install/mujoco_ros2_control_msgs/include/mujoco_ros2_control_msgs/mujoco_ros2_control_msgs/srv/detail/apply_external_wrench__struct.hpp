// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from mujoco_ros2_control_msgs:srv/ApplyExternalWrench.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__APPLY_EXTERNAL_WRENCH__STRUCT_HPP_
#define MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__APPLY_EXTERNAL_WRENCH__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


// Include directives for member types
// Member 'wrenches'
#include "mujoco_ros2_control_msgs/msg/detail/external_wrench_array__struct.hpp"

#ifndef _WIN32
# define DEPRECATED__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request __attribute__((deprecated))
#else
# define DEPRECATED__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request __declspec(deprecated)
#endif

namespace mujoco_ros2_control_msgs
{

namespace srv
{

// message struct
template<class ContainerAllocator>
struct ApplyExternalWrench_Request_
{
  using Type = ApplyExternalWrench_Request_<ContainerAllocator>;

  explicit ApplyExternalWrench_Request_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : wrenches(_init)
  {
    (void)_init;
  }

  explicit ApplyExternalWrench_Request_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : wrenches(_alloc, _init)
  {
    (void)_init;
  }

  // field types and members
  using _wrenches_type =
    mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator>;
  _wrenches_type wrenches;

  // setters for named parameter idiom
  Type & set__wrenches(
    const mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator> & _arg)
  {
    this->wrenches = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator> *;
  using ConstRawPtr =
    const mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request
    std::shared_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request
    std::shared_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const ApplyExternalWrench_Request_ & other) const
  {
    if (this->wrenches != other.wrenches) {
      return false;
    }
    return true;
  }
  bool operator!=(const ApplyExternalWrench_Request_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct ApplyExternalWrench_Request_

// alias to use template instance with default allocator
using ApplyExternalWrench_Request =
  mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request_<std::allocator<void>>;

// constant definitions

}  // namespace srv

}  // namespace mujoco_ros2_control_msgs


#ifndef _WIN32
# define DEPRECATED__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response __attribute__((deprecated))
#else
# define DEPRECATED__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response __declspec(deprecated)
#endif

namespace mujoco_ros2_control_msgs
{

namespace srv
{

// message struct
template<class ContainerAllocator>
struct ApplyExternalWrench_Response_
{
  using Type = ApplyExternalWrench_Response_<ContainerAllocator>;

  explicit ApplyExternalWrench_Response_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->success = false;
      this->message = "";
    }
  }

  explicit ApplyExternalWrench_Response_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : message(_alloc)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->success = false;
      this->message = "";
    }
  }

  // field types and members
  using _success_type =
    bool;
  _success_type success;
  using _message_type =
    std::basic_string<char, std::char_traits<char>, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<char>>;
  _message_type message;

  // setters for named parameter idiom
  Type & set__success(
    const bool & _arg)
  {
    this->success = _arg;
    return *this;
  }
  Type & set__message(
    const std::basic_string<char, std::char_traits<char>, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<char>> & _arg)
  {
    this->message = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator> *;
  using ConstRawPtr =
    const mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response
    std::shared_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response
    std::shared_ptr<mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const ApplyExternalWrench_Response_ & other) const
  {
    if (this->success != other.success) {
      return false;
    }
    if (this->message != other.message) {
      return false;
    }
    return true;
  }
  bool operator!=(const ApplyExternalWrench_Response_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct ApplyExternalWrench_Response_

// alias to use template instance with default allocator
using ApplyExternalWrench_Response =
  mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response_<std::allocator<void>>;

// constant definitions

}  // namespace srv

}  // namespace mujoco_ros2_control_msgs

namespace mujoco_ros2_control_msgs
{

namespace srv
{

struct ApplyExternalWrench
{
  using Request = mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Request;
  using Response = mujoco_ros2_control_msgs::srv::ApplyExternalWrench_Response;
};

}  // namespace srv

}  // namespace mujoco_ros2_control_msgs

#endif  // MUJOCO_ROS2_CONTROL_MSGS__SRV__DETAIL__APPLY_EXTERNAL_WRENCH__STRUCT_HPP_
