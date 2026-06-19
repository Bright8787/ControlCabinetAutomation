// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from mujoco_ros2_control_msgs:msg/ExternalWrench.idl
// generated code does not contain a copyright notice

#ifndef MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__STRUCT_HPP_
#define MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


// Include directives for member types
// Member 'header'
#include "std_msgs/msg/detail/header__struct.hpp"
// Member 'wrench'
#include "geometry_msgs/msg/detail/wrench_stamped__struct.hpp"
// Member 'application_point'
#include "geometry_msgs/msg/detail/point__struct.hpp"
// Member 'duration'
// Member 'ramp_down_duration'
#include "builtin_interfaces/msg/detail/duration__struct.hpp"

#ifndef _WIN32
# define DEPRECATED__mujoco_ros2_control_msgs__msg__ExternalWrench __attribute__((deprecated))
#else
# define DEPRECATED__mujoco_ros2_control_msgs__msg__ExternalWrench __declspec(deprecated)
#endif

namespace mujoco_ros2_control_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct ExternalWrench_
{
  using Type = ExternalWrench_<ContainerAllocator>;

  explicit ExternalWrench_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : header(_init),
    wrench(_init),
    application_point(_init),
    duration(_init),
    ramp_down_duration(_init)
  {
    (void)_init;
  }

  explicit ExternalWrench_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : header(_alloc, _init),
    wrench(_alloc, _init),
    application_point(_alloc, _init),
    duration(_alloc, _init),
    ramp_down_duration(_alloc, _init)
  {
    (void)_init;
  }

  // field types and members
  using _header_type =
    std_msgs::msg::Header_<ContainerAllocator>;
  _header_type header;
  using _wrench_type =
    geometry_msgs::msg::WrenchStamped_<ContainerAllocator>;
  _wrench_type wrench;
  using _application_point_type =
    geometry_msgs::msg::Point_<ContainerAllocator>;
  _application_point_type application_point;
  using _duration_type =
    builtin_interfaces::msg::Duration_<ContainerAllocator>;
  _duration_type duration;
  using _ramp_down_duration_type =
    builtin_interfaces::msg::Duration_<ContainerAllocator>;
  _ramp_down_duration_type ramp_down_duration;

  // setters for named parameter idiom
  Type & set__header(
    const std_msgs::msg::Header_<ContainerAllocator> & _arg)
  {
    this->header = _arg;
    return *this;
  }
  Type & set__wrench(
    const geometry_msgs::msg::WrenchStamped_<ContainerAllocator> & _arg)
  {
    this->wrench = _arg;
    return *this;
  }
  Type & set__application_point(
    const geometry_msgs::msg::Point_<ContainerAllocator> & _arg)
  {
    this->application_point = _arg;
    return *this;
  }
  Type & set__duration(
    const builtin_interfaces::msg::Duration_<ContainerAllocator> & _arg)
  {
    this->duration = _arg;
    return *this;
  }
  Type & set__ramp_down_duration(
    const builtin_interfaces::msg::Duration_<ContainerAllocator> & _arg)
  {
    this->ramp_down_duration = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator> *;
  using ConstRawPtr =
    const mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__mujoco_ros2_control_msgs__msg__ExternalWrench
    std::shared_ptr<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__mujoco_ros2_control_msgs__msg__ExternalWrench
    std::shared_ptr<mujoco_ros2_control_msgs::msg::ExternalWrench_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const ExternalWrench_ & other) const
  {
    if (this->header != other.header) {
      return false;
    }
    if (this->wrench != other.wrench) {
      return false;
    }
    if (this->application_point != other.application_point) {
      return false;
    }
    if (this->duration != other.duration) {
      return false;
    }
    if (this->ramp_down_duration != other.ramp_down_duration) {
      return false;
    }
    return true;
  }
  bool operator!=(const ExternalWrench_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct ExternalWrench_

// alias to use template instance with default allocator
using ExternalWrench =
  mujoco_ros2_control_msgs::msg::ExternalWrench_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace mujoco_ros2_control_msgs

#endif  // MUJOCO_ROS2_CONTROL_MSGS__MSG__DETAIL__EXTERNAL_WRENCH__STRUCT_HPP_
