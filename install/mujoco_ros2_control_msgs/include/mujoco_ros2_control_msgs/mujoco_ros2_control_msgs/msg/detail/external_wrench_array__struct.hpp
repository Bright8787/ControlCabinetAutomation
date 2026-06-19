// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from mujoco_ros2_control_msgs:msg/ExternalWrenchArray.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__STRUCT_HPP_
#define MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


// Include directives for member types
// Member 'external_wrenches'
#include "mujoco_ros2_control_msgs/msg/detail/external_wrench__struct.hpp"

#ifndef _WIN32
# define DEPRECATED__mujoco_ros2_control_msgs__msg__ExternalWrenchArray __attribute__((deprecated))
#else
# define DEPRECATED__mujoco_ros2_control_msgs__msg__ExternalWrenchArray __declspec(deprecated)
#endif

namespace mujoco_ros2_control_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct ExternalWrenchArray_
{
  using Type = ExternalWrenchArray_<ContainerAllocator>;

  explicit ExternalWrenchArray_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_init;
  }

  explicit ExternalWrenchArray_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_init;
    (void)_alloc;
  }

  // field types and members
  using _external_wrenches_type =
    std::vector<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator>, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator>>>;
  _external_wrenches_type external_wrenches;

  // setters for named parameter idiom
  Type & set__external_wrenches(
    const std::vector<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator>, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator>>> & _arg)
  {
    this->external_wrenches = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator> *;
  using ConstRawPtr =
    const mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__mujoco_ros2_control_msgs__msg__ExternalWrenchArray
    std::shared_ptr<mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__mujoco_ros2_control_msgs__msg__ExternalWrenchArray
    std::shared_ptr<mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const ExternalWrenchArray_ & other) const
  {
    if (this->external_wrenches != other.external_wrenches) {
      return false;
    }
    return true;
  }
  bool operator!=(const ExternalWrenchArray_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct ExternalWrenchArray_

// alias to use template instance with default allocator
using ExternalWrenchArray =
  mujoco_ros2_control_msgs::msg::ExternalWrenchArray_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace mujoco_ros2_control_msgs

#endif  // MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH_ARRAY__STRUCT_HPP_
