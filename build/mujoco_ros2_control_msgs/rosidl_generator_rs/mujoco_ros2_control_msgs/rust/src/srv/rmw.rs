#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};



#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__ResetWorld_Request() -> *const std::ffi::c_void;
}

#[link(name = "mujoco_ros2_control_msgs__rosidl_generator_c")]
extern "C" {
    fn mujoco_ros2_control_msgs__srv__ResetWorld_Request__init(msg: *mut ResetWorld_Request) -> bool;
    fn mujoco_ros2_control_msgs__srv__ResetWorld_Request__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<ResetWorld_Request>, size: usize) -> bool;
    fn mujoco_ros2_control_msgs__srv__ResetWorld_Request__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<ResetWorld_Request>);
    fn mujoco_ros2_control_msgs__srv__ResetWorld_Request__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<ResetWorld_Request>, out_seq: *mut rosidl_runtime_rs::Sequence<ResetWorld_Request>) -> bool;
}

// Corresponds to mujoco_ros2_control_msgs__srv__ResetWorld_Request
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ResetWorld_Request {

    // This member is not documented.
    #[allow(missing_docs)]
    pub keyframe: rosidl_runtime_rs::String,

}



impl Default for ResetWorld_Request {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !mujoco_ros2_control_msgs__srv__ResetWorld_Request__init(&mut msg as *mut _) {
        panic!("Call to mujoco_ros2_control_msgs__srv__ResetWorld_Request__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for ResetWorld_Request {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ResetWorld_Request__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ResetWorld_Request__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ResetWorld_Request__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for ResetWorld_Request {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for ResetWorld_Request where Self: Sized {
  const TYPE_NAME: &'static str = "mujoco_ros2_control_msgs/srv/ResetWorld_Request";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__ResetWorld_Request() }
  }
}


#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__ResetWorld_Response() -> *const std::ffi::c_void;
}

#[link(name = "mujoco_ros2_control_msgs__rosidl_generator_c")]
extern "C" {
    fn mujoco_ros2_control_msgs__srv__ResetWorld_Response__init(msg: *mut ResetWorld_Response) -> bool;
    fn mujoco_ros2_control_msgs__srv__ResetWorld_Response__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<ResetWorld_Response>, size: usize) -> bool;
    fn mujoco_ros2_control_msgs__srv__ResetWorld_Response__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<ResetWorld_Response>);
    fn mujoco_ros2_control_msgs__srv__ResetWorld_Response__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<ResetWorld_Response>, out_seq: *mut rosidl_runtime_rs::Sequence<ResetWorld_Response>) -> bool;
}

// Corresponds to mujoco_ros2_control_msgs__srv__ResetWorld_Response
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ResetWorld_Response {

    // This member is not documented.
    #[allow(missing_docs)]
    pub success: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub message: rosidl_runtime_rs::String,

}



impl Default for ResetWorld_Response {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !mujoco_ros2_control_msgs__srv__ResetWorld_Response__init(&mut msg as *mut _) {
        panic!("Call to mujoco_ros2_control_msgs__srv__ResetWorld_Response__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for ResetWorld_Response {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ResetWorld_Response__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ResetWorld_Response__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ResetWorld_Response__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for ResetWorld_Response {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for ResetWorld_Response where Self: Sized {
  const TYPE_NAME: &'static str = "mujoco_ros2_control_msgs/srv/ResetWorld_Response";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__ResetWorld_Response() }
  }
}


#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__SetPause_Request() -> *const std::ffi::c_void;
}

#[link(name = "mujoco_ros2_control_msgs__rosidl_generator_c")]
extern "C" {
    fn mujoco_ros2_control_msgs__srv__SetPause_Request__init(msg: *mut SetPause_Request) -> bool;
    fn mujoco_ros2_control_msgs__srv__SetPause_Request__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<SetPause_Request>, size: usize) -> bool;
    fn mujoco_ros2_control_msgs__srv__SetPause_Request__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<SetPause_Request>);
    fn mujoco_ros2_control_msgs__srv__SetPause_Request__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<SetPause_Request>, out_seq: *mut rosidl_runtime_rs::Sequence<SetPause_Request>) -> bool;
}

// Corresponds to mujoco_ros2_control_msgs__srv__SetPause_Request
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct SetPause_Request {

    // This member is not documented.
    #[allow(missing_docs)]
    pub paused: bool,

}



impl Default for SetPause_Request {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !mujoco_ros2_control_msgs__srv__SetPause_Request__init(&mut msg as *mut _) {
        panic!("Call to mujoco_ros2_control_msgs__srv__SetPause_Request__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for SetPause_Request {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__SetPause_Request__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__SetPause_Request__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__SetPause_Request__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for SetPause_Request {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for SetPause_Request where Self: Sized {
  const TYPE_NAME: &'static str = "mujoco_ros2_control_msgs/srv/SetPause_Request";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__SetPause_Request() }
  }
}


#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__SetPause_Response() -> *const std::ffi::c_void;
}

#[link(name = "mujoco_ros2_control_msgs__rosidl_generator_c")]
extern "C" {
    fn mujoco_ros2_control_msgs__srv__SetPause_Response__init(msg: *mut SetPause_Response) -> bool;
    fn mujoco_ros2_control_msgs__srv__SetPause_Response__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<SetPause_Response>, size: usize) -> bool;
    fn mujoco_ros2_control_msgs__srv__SetPause_Response__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<SetPause_Response>);
    fn mujoco_ros2_control_msgs__srv__SetPause_Response__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<SetPause_Response>, out_seq: *mut rosidl_runtime_rs::Sequence<SetPause_Response>) -> bool;
}

// Corresponds to mujoco_ros2_control_msgs__srv__SetPause_Response
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct SetPause_Response {

    // This member is not documented.
    #[allow(missing_docs)]
    pub success: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub message: rosidl_runtime_rs::String,

}



impl Default for SetPause_Response {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !mujoco_ros2_control_msgs__srv__SetPause_Response__init(&mut msg as *mut _) {
        panic!("Call to mujoco_ros2_control_msgs__srv__SetPause_Response__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for SetPause_Response {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__SetPause_Response__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__SetPause_Response__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__SetPause_Response__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for SetPause_Response {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for SetPause_Response where Self: Sized {
  const TYPE_NAME: &'static str = "mujoco_ros2_control_msgs/srv/SetPause_Response";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__SetPause_Response() }
  }
}


#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__StepSimulation_Request() -> *const std::ffi::c_void;
}

#[link(name = "mujoco_ros2_control_msgs__rosidl_generator_c")]
extern "C" {
    fn mujoco_ros2_control_msgs__srv__StepSimulation_Request__init(msg: *mut StepSimulation_Request) -> bool;
    fn mujoco_ros2_control_msgs__srv__StepSimulation_Request__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<StepSimulation_Request>, size: usize) -> bool;
    fn mujoco_ros2_control_msgs__srv__StepSimulation_Request__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<StepSimulation_Request>);
    fn mujoco_ros2_control_msgs__srv__StepSimulation_Request__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<StepSimulation_Request>, out_seq: *mut rosidl_runtime_rs::Sequence<StepSimulation_Request>) -> bool;
}

// Corresponds to mujoco_ros2_control_msgs__srv__StepSimulation_Request
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct StepSimulation_Request {

    // This member is not documented.
    #[allow(missing_docs)]
    pub steps: u32,

}



impl Default for StepSimulation_Request {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !mujoco_ros2_control_msgs__srv__StepSimulation_Request__init(&mut msg as *mut _) {
        panic!("Call to mujoco_ros2_control_msgs__srv__StepSimulation_Request__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for StepSimulation_Request {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__StepSimulation_Request__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__StepSimulation_Request__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__StepSimulation_Request__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for StepSimulation_Request {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for StepSimulation_Request where Self: Sized {
  const TYPE_NAME: &'static str = "mujoco_ros2_control_msgs/srv/StepSimulation_Request";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__StepSimulation_Request() }
  }
}


#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__StepSimulation_Response() -> *const std::ffi::c_void;
}

#[link(name = "mujoco_ros2_control_msgs__rosidl_generator_c")]
extern "C" {
    fn mujoco_ros2_control_msgs__srv__StepSimulation_Response__init(msg: *mut StepSimulation_Response) -> bool;
    fn mujoco_ros2_control_msgs__srv__StepSimulation_Response__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<StepSimulation_Response>, size: usize) -> bool;
    fn mujoco_ros2_control_msgs__srv__StepSimulation_Response__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<StepSimulation_Response>);
    fn mujoco_ros2_control_msgs__srv__StepSimulation_Response__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<StepSimulation_Response>, out_seq: *mut rosidl_runtime_rs::Sequence<StepSimulation_Response>) -> bool;
}

// Corresponds to mujoco_ros2_control_msgs__srv__StepSimulation_Response
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct StepSimulation_Response {

    // This member is not documented.
    #[allow(missing_docs)]
    pub success: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub message: rosidl_runtime_rs::String,

}



impl Default for StepSimulation_Response {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !mujoco_ros2_control_msgs__srv__StepSimulation_Response__init(&mut msg as *mut _) {
        panic!("Call to mujoco_ros2_control_msgs__srv__StepSimulation_Response__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for StepSimulation_Response {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__StepSimulation_Response__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__StepSimulation_Response__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__StepSimulation_Response__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for StepSimulation_Response {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for StepSimulation_Response where Self: Sized {
  const TYPE_NAME: &'static str = "mujoco_ros2_control_msgs/srv/StepSimulation_Response";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__StepSimulation_Response() }
  }
}


#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request() -> *const std::ffi::c_void;
}

#[link(name = "mujoco_ros2_control_msgs__rosidl_generator_c")]
extern "C" {
    fn mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request__init(msg: *mut ApplyExternalWrench_Request) -> bool;
    fn mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<ApplyExternalWrench_Request>, size: usize) -> bool;
    fn mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<ApplyExternalWrench_Request>);
    fn mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<ApplyExternalWrench_Request>, out_seq: *mut rosidl_runtime_rs::Sequence<ApplyExternalWrench_Request>) -> bool;
}

// Corresponds to mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ApplyExternalWrench_Request {
    /// Array of wrenches to apply simultaneously.
    pub wrenches: super::super::msg::rmw::ExternalWrenchArray,

}



impl Default for ApplyExternalWrench_Request {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request__init(&mut msg as *mut _) {
        panic!("Call to mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for ApplyExternalWrench_Request {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for ApplyExternalWrench_Request {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for ApplyExternalWrench_Request where Self: Sized {
  const TYPE_NAME: &'static str = "mujoco_ros2_control_msgs/srv/ApplyExternalWrench_Request";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request() }
  }
}


#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response() -> *const std::ffi::c_void;
}

#[link(name = "mujoco_ros2_control_msgs__rosidl_generator_c")]
extern "C" {
    fn mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response__init(msg: *mut ApplyExternalWrench_Response) -> bool;
    fn mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<ApplyExternalWrench_Response>, size: usize) -> bool;
    fn mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<ApplyExternalWrench_Response>);
    fn mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<ApplyExternalWrench_Response>, out_seq: *mut rosidl_runtime_rs::Sequence<ApplyExternalWrench_Response>) -> bool;
}

// Corresponds to mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ApplyExternalWrench_Response {
    /// True if all wrenches were accepted and scheduled.
    pub success: bool,

    /// Human-readable status message (e.g. error description when success is false).
    pub message: rosidl_runtime_rs::String,

}



impl Default for ApplyExternalWrench_Response {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response__init(&mut msg as *mut _) {
        panic!("Call to mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for ApplyExternalWrench_Response {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for ApplyExternalWrench_Response {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for ApplyExternalWrench_Response where Self: Sized {
  const TYPE_NAME: &'static str = "mujoco_ros2_control_msgs/srv/ApplyExternalWrench_Response";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response() }
  }
}






#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_service_type_support_handle__mujoco_ros2_control_msgs__srv__ResetWorld() -> *const std::ffi::c_void;
}

// Corresponds to mujoco_ros2_control_msgs__srv__ResetWorld
#[allow(missing_docs, non_camel_case_types)]
pub struct ResetWorld;

impl rosidl_runtime_rs::Service for ResetWorld {
    type Request = ResetWorld_Request;
    type Response = ResetWorld_Response;

    fn get_type_support() -> *const std::ffi::c_void {
        // SAFETY: No preconditions for this function.
        unsafe { rosidl_typesupport_c__get_service_type_support_handle__mujoco_ros2_control_msgs__srv__ResetWorld() }
    }
}




#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_service_type_support_handle__mujoco_ros2_control_msgs__srv__SetPause() -> *const std::ffi::c_void;
}

// Corresponds to mujoco_ros2_control_msgs__srv__SetPause
#[allow(missing_docs, non_camel_case_types)]
pub struct SetPause;

impl rosidl_runtime_rs::Service for SetPause {
    type Request = SetPause_Request;
    type Response = SetPause_Response;

    fn get_type_support() -> *const std::ffi::c_void {
        // SAFETY: No preconditions for this function.
        unsafe { rosidl_typesupport_c__get_service_type_support_handle__mujoco_ros2_control_msgs__srv__SetPause() }
    }
}




#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_service_type_support_handle__mujoco_ros2_control_msgs__srv__StepSimulation() -> *const std::ffi::c_void;
}

// Corresponds to mujoco_ros2_control_msgs__srv__StepSimulation
#[allow(missing_docs, non_camel_case_types)]
pub struct StepSimulation;

impl rosidl_runtime_rs::Service for StepSimulation {
    type Request = StepSimulation_Request;
    type Response = StepSimulation_Response;

    fn get_type_support() -> *const std::ffi::c_void {
        // SAFETY: No preconditions for this function.
        unsafe { rosidl_typesupport_c__get_service_type_support_handle__mujoco_ros2_control_msgs__srv__StepSimulation() }
    }
}




#[link(name = "mujoco_ros2_control_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_service_type_support_handle__mujoco_ros2_control_msgs__srv__ApplyExternalWrench() -> *const std::ffi::c_void;
}

// Corresponds to mujoco_ros2_control_msgs__srv__ApplyExternalWrench
#[allow(missing_docs, non_camel_case_types)]
pub struct ApplyExternalWrench;

impl rosidl_runtime_rs::Service for ApplyExternalWrench {
    type Request = ApplyExternalWrench_Request;
    type Response = ApplyExternalWrench_Response;

    fn get_type_support() -> *const std::ffi::c_void {
        // SAFETY: No preconditions for this function.
        unsafe { rosidl_typesupport_c__get_service_type_support_handle__mujoco_ros2_control_msgs__srv__ApplyExternalWrench() }
    }
}


