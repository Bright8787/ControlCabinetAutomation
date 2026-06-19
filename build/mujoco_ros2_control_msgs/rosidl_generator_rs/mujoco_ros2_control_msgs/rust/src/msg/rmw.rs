#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};


#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__msg__ExternalWrench() -> *const std::ffi::c_void;
}

#[link(name = "mujoco_ros2_control_msgs__rosidl_generator_c")]
extern "C" {
    fn mujoco_ros2_control_msgs__msg__ExternalWrench__init(msg: *mut ExternalWrench) -> bool;
    fn mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<ExternalWrench>, size: usize) -> bool;
    fn mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<ExternalWrench>);
    fn mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<ExternalWrench>, out_seq: *mut rosidl_runtime_rs::Sequence<ExternalWrench>) -> bool;
}

// Corresponds to mujoco_ros2_control_msgs__msg__ExternalWrench
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// Apply an external wrench to a named body/link in the MuJoCo simulation
/// for a given duration.

#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ExternalWrench {
    /// Standard ROS header (stamp, frame_id)
    pub header: std_msgs::msg::rmw::Header,

    /// Wrench expressed in the world frame.
    ///   frame_id should be the name of the link/body the wrench is applied to (must match the MJCF body name).
    ///   force  [N]   – linear force  (x, y, z)
    ///   torque [N·m] – angular moment (x, y, z)
    pub wrench: geometry_msgs::msg::rmw::WrenchStamped,

    /// Point of force application expressed in the body's local frame
    /// (relative to the body frame origin, in metres).
    /// A zero vector applies the force at the body frame origin.
    pub application_point: geometry_msgs::msg::rmw::Point,

    /// How long the wrench remains active.
    /// A zero duration applies the wrench for a single simulation step.
    pub duration: builtin_interfaces::msg::rmw::Duration,

    /// Optional ramp-down window at the end of the duration over which the wrench
    /// magnitude is linearly scaled from 1.0 to 0.0.  Must be <= duration.
    /// A zero value (default) produces the original abrupt cut-off behaviour.
    pub ramp_down_duration: builtin_interfaces::msg::rmw::Duration,

}



impl Default for ExternalWrench {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !mujoco_ros2_control_msgs__msg__ExternalWrench__init(&mut msg as *mut _) {
        panic!("Call to mujoco_ros2_control_msgs__msg__ExternalWrench__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for ExternalWrench {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__msg__ExternalWrench__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for ExternalWrench {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for ExternalWrench where Self: Sized {
  const TYPE_NAME: &'static str = "mujoco_ros2_control_msgs/msg/ExternalWrench";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__msg__ExternalWrench() }
  }
}


#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__msg__ExternalWrenchArray() -> *const std::ffi::c_void;
}

#[link(name = "mujoco_ros2_control_msgs__rosidl_generator_c")]
extern "C" {
    fn mujoco_ros2_control_msgs__msg__ExternalWrenchArray__init(msg: *mut ExternalWrenchArray) -> bool;
    fn mujoco_ros2_control_msgs__msg__ExternalWrenchArray__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<ExternalWrenchArray>, size: usize) -> bool;
    fn mujoco_ros2_control_msgs__msg__ExternalWrenchArray__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<ExternalWrenchArray>);
    fn mujoco_ros2_control_msgs__msg__ExternalWrenchArray__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<ExternalWrenchArray>, out_seq: *mut rosidl_runtime_rs::Sequence<ExternalWrenchArray>) -> bool;
}

// Corresponds to mujoco_ros2_control_msgs__msg__ExternalWrenchArray
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// Array of external wrenches to apply simultaneously to one or more bodies
/// in the MuJoCo simulation.  Publish this message to apply multiple wrenches
/// in a single update cycle; each entry is processed independently.

#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ExternalWrenchArray {
    /// List of wrenches to apply; see ExternalWrench.msg for per-entry fields.
    pub external_wrenches: rosidl_runtime_rs::Sequence<super::super::msg::rmw::ExternalWrench>,

}



impl Default for ExternalWrenchArray {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !mujoco_ros2_control_msgs__msg__ExternalWrenchArray__init(&mut msg as *mut _) {
        panic!("Call to mujoco_ros2_control_msgs__msg__ExternalWrenchArray__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for ExternalWrenchArray {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__msg__ExternalWrenchArray__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__msg__ExternalWrenchArray__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__msg__ExternalWrenchArray__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for ExternalWrenchArray {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for ExternalWrenchArray where Self: Sized {
  const TYPE_NAME: &'static str = "mujoco_ros2_control_msgs/msg/ExternalWrenchArray";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__msg__ExternalWrenchArray() }
  }
}


