// generated from rosidl_generator_c/resource/idl__functions.c.em
// with input from mujoco_ros2_control_msgs:msg/ExternalWrench.idl
// generated code does not contain a copyright notice
#include "mujoco_ros2_control_msgs/msg/detail/external_wrench__functions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "rcutils/allocator.h"


// Include directives for member types
// Member `header`
#include "std_msgs/msg/detail/header__functions.h"
// Member `wrench`
#include "geometry_msgs/msg/detail/wrench_stamped__functions.h"
// Member `application_point`
#include "geometry_msgs/msg/detail/point__functions.h"
// Member `duration`
// Member `ramp_down_duration`
#include "builtin_interfaces/msg/detail/duration__functions.h"

bool
mujoco_ros2_control_msgs__msg__ExternalWrench__init(mujoco_ros2_control_msgs__msg__ExternalWrench * msg)
{
  if (!msg) {
    return false;
  }
  // header
  if (!std_msgs__msg__Header__init(&msg->header)) {
    mujoco_ros2_control_msgs__msg__ExternalWrench__fini(msg);
    return false;
  }
  // wrench
  if (!geometry_msgs__msg__WrenchStamped__init(&msg->wrench)) {
    mujoco_ros2_control_msgs__msg__ExternalWrench__fini(msg);
    return false;
  }
  // application_point
  if (!geometry_msgs__msg__Point__init(&msg->application_point)) {
    mujoco_ros2_control_msgs__msg__ExternalWrench__fini(msg);
    return false;
  }
  // duration
  if (!builtin_interfaces__msg__Duration__init(&msg->duration)) {
    mujoco_ros2_control_msgs__msg__ExternalWrench__fini(msg);
    return false;
  }
  // ramp_down_duration
  if (!builtin_interfaces__msg__Duration__init(&msg->ramp_down_duration)) {
    mujoco_ros2_control_msgs__msg__ExternalWrench__fini(msg);
    return false;
  }
  return true;
}

void
mujoco_ros2_control_msgs__msg__ExternalWrench__fini(mujoco_ros2_control_msgs__msg__ExternalWrench * msg)
{
  if (!msg) {
    return;
  }
  // header
  std_msgs__msg__Header__fini(&msg->header);
  // wrench
  geometry_msgs__msg__WrenchStamped__fini(&msg->wrench);
  // application_point
  geometry_msgs__msg__Point__fini(&msg->application_point);
  // duration
  builtin_interfaces__msg__Duration__fini(&msg->duration);
  // ramp_down_duration
  builtin_interfaces__msg__Duration__fini(&msg->ramp_down_duration);
}

bool
mujoco_ros2_control_msgs__msg__ExternalWrench__are_equal(const mujoco_ros2_control_msgs__msg__ExternalWrench * lhs, const mujoco_ros2_control_msgs__msg__ExternalWrench * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  // header
  if (!std_msgs__msg__Header__are_equal(
      &(lhs->header), &(rhs->header)))
  {
    return false;
  }
  // wrench
  if (!geometry_msgs__msg__WrenchStamped__are_equal(
      &(lhs->wrench), &(rhs->wrench)))
  {
    return false;
  }
  // application_point
  if (!geometry_msgs__msg__Point__are_equal(
      &(lhs->application_point), &(rhs->application_point)))
  {
    return false;
  }
  // duration
  if (!builtin_interfaces__msg__Duration__are_equal(
      &(lhs->duration), &(rhs->duration)))
  {
    return false;
  }
  // ramp_down_duration
  if (!builtin_interfaces__msg__Duration__are_equal(
      &(lhs->ramp_down_duration), &(rhs->ramp_down_duration)))
  {
    return false;
  }
  return true;
}

bool
mujoco_ros2_control_msgs__msg__ExternalWrench__copy(
  const mujoco_ros2_control_msgs__msg__ExternalWrench * input,
  mujoco_ros2_control_msgs__msg__ExternalWrench * output)
{
  if (!input || !output) {
    return false;
  }
  // header
  if (!std_msgs__msg__Header__copy(
      &(input->header), &(output->header)))
  {
    return false;
  }
  // wrench
  if (!geometry_msgs__msg__WrenchStamped__copy(
      &(input->wrench), &(output->wrench)))
  {
    return false;
  }
  // application_point
  if (!geometry_msgs__msg__Point__copy(
      &(input->application_point), &(output->application_point)))
  {
    return false;
  }
  // duration
  if (!builtin_interfaces__msg__Duration__copy(
      &(input->duration), &(output->duration)))
  {
    return false;
  }
  // ramp_down_duration
  if (!builtin_interfaces__msg__Duration__copy(
      &(input->ramp_down_duration), &(output->ramp_down_duration)))
  {
    return false;
  }
  return true;
}

mujoco_ros2_control_msgs__msg__ExternalWrench *
mujoco_ros2_control_msgs__msg__ExternalWrench__create()
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  mujoco_ros2_control_msgs__msg__ExternalWrench * msg = (mujoco_ros2_control_msgs__msg__ExternalWrench *)allocator.allocate(sizeof(mujoco_ros2_control_msgs__msg__ExternalWrench), allocator.state);
  if (!msg) {
    return NULL;
  }
  memset(msg, 0, sizeof(mujoco_ros2_control_msgs__msg__ExternalWrench));
  bool success = mujoco_ros2_control_msgs__msg__ExternalWrench__init(msg);
  if (!success) {
    allocator.deallocate(msg, allocator.state);
    return NULL;
  }
  return msg;
}

void
mujoco_ros2_control_msgs__msg__ExternalWrench__destroy(mujoco_ros2_control_msgs__msg__ExternalWrench * msg)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (msg) {
    mujoco_ros2_control_msgs__msg__ExternalWrench__fini(msg);
  }
  allocator.deallocate(msg, allocator.state);
}


bool
mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__init(mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * array, size_t size)
{
  if (!array) {
    return false;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  mujoco_ros2_control_msgs__msg__ExternalWrench * data = NULL;

  if (size) {
    data = (mujoco_ros2_control_msgs__msg__ExternalWrench *)allocator.zero_allocate(size, sizeof(mujoco_ros2_control_msgs__msg__ExternalWrench), allocator.state);
    if (!data) {
      return false;
    }
    // initialize all array elements
    size_t i;
    for (i = 0; i < size; ++i) {
      bool success = mujoco_ros2_control_msgs__msg__ExternalWrench__init(&data[i]);
      if (!success) {
        break;
      }
    }
    if (i < size) {
      // if initialization failed finalize the already initialized array elements
      for (; i > 0; --i) {
        mujoco_ros2_control_msgs__msg__ExternalWrench__fini(&data[i - 1]);
      }
      allocator.deallocate(data, allocator.state);
      return false;
    }
  }
  array->data = data;
  array->size = size;
  array->capacity = size;
  return true;
}

void
mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__fini(mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * array)
{
  if (!array) {
    return;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();

  if (array->data) {
    // ensure that data and capacity values are consistent
    assert(array->capacity > 0);
    // finalize all array elements
    for (size_t i = 0; i < array->capacity; ++i) {
      mujoco_ros2_control_msgs__msg__ExternalWrench__fini(&array->data[i]);
    }
    allocator.deallocate(array->data, allocator.state);
    array->data = NULL;
    array->size = 0;
    array->capacity = 0;
  } else {
    // ensure that data, size, and capacity values are consistent
    assert(0 == array->size);
    assert(0 == array->capacity);
  }
}

mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence *
mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__create(size_t size)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * array = (mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence *)allocator.allocate(sizeof(mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence), allocator.state);
  if (!array) {
    return NULL;
  }
  bool success = mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__init(array, size);
  if (!success) {
    allocator.deallocate(array, allocator.state);
    return NULL;
  }
  return array;
}

void
mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__destroy(mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * array)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (array) {
    mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__fini(array);
  }
  allocator.deallocate(array, allocator.state);
}

bool
mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__are_equal(const mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * lhs, const mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  if (lhs->size != rhs->size) {
    return false;
  }
  for (size_t i = 0; i < lhs->size; ++i) {
    if (!mujoco_ros2_control_msgs__msg__ExternalWrench__are_equal(&(lhs->data[i]), &(rhs->data[i]))) {
      return false;
    }
  }
  return true;
}

bool
mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__copy(
  const mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * input,
  mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence * output)
{
  if (!input || !output) {
    return false;
  }
  if (output->capacity < input->size) {
    const size_t allocation_size =
      input->size * sizeof(mujoco_ros2_control_msgs__msg__ExternalWrench);
    rcutils_allocator_t allocator = rcutils_get_default_allocator();
    mujoco_ros2_control_msgs__msg__ExternalWrench * data =
      (mujoco_ros2_control_msgs__msg__ExternalWrench *)allocator.reallocate(
      output->data, allocation_size, allocator.state);
    if (!data) {
      return false;
    }
    // If reallocation succeeded, memory may or may not have been moved
    // to fulfill the allocation request, invalidating output->data.
    output->data = data;
    for (size_t i = output->capacity; i < input->size; ++i) {
      if (!mujoco_ros2_control_msgs__msg__ExternalWrench__init(&output->data[i])) {
        // If initialization of any new item fails, roll back
        // all previously initialized items. Existing items
        // in output are to be left unmodified.
        for (; i-- > output->capacity; ) {
          mujoco_ros2_control_msgs__msg__ExternalWrench__fini(&output->data[i]);
        }
        return false;
      }
    }
    output->capacity = input->size;
  }
  output->size = input->size;
  for (size_t i = 0; i < input->size; ++i) {
    if (!mujoco_ros2_control_msgs__msg__ExternalWrench__copy(
        &(input->data[i]), &(output->data[i])))
    {
      return false;
    }
  }
  return true;
}
