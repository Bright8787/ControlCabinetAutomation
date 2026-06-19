#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};




// Corresponds to mujoco_ros2_control_msgs__srv__ResetWorld_Request

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ResetWorld_Request {

    // This member is not documented.
    #[allow(missing_docs)]
    pub keyframe: std::string::String,

}



impl Default for ResetWorld_Request {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::ResetWorld_Request::default())
  }
}

impl rosidl_runtime_rs::Message for ResetWorld_Request {
  type RmwMsg = super::srv::rmw::ResetWorld_Request;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        keyframe: msg.keyframe.as_str().into(),
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        keyframe: msg.keyframe.as_str().into(),
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      keyframe: msg.keyframe.to_string(),
    }
  }
}


// Corresponds to mujoco_ros2_control_msgs__srv__ResetWorld_Response

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ResetWorld_Response {

    // This member is not documented.
    #[allow(missing_docs)]
    pub success: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub message: std::string::String,

}



impl Default for ResetWorld_Response {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::ResetWorld_Response::default())
  }
}

impl rosidl_runtime_rs::Message for ResetWorld_Response {
  type RmwMsg = super::srv::rmw::ResetWorld_Response;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        success: msg.success,
        message: msg.message.as_str().into(),
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      success: msg.success,
        message: msg.message.as_str().into(),
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      success: msg.success,
      message: msg.message.to_string(),
    }
  }
}


// Corresponds to mujoco_ros2_control_msgs__srv__SetPause_Request

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct SetPause_Request {

    // This member is not documented.
    #[allow(missing_docs)]
    pub paused: bool,

}



impl Default for SetPause_Request {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::SetPause_Request::default())
  }
}

impl rosidl_runtime_rs::Message for SetPause_Request {
  type RmwMsg = super::srv::rmw::SetPause_Request;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        paused: msg.paused,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      paused: msg.paused,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      paused: msg.paused,
    }
  }
}


// Corresponds to mujoco_ros2_control_msgs__srv__SetPause_Response

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct SetPause_Response {

    // This member is not documented.
    #[allow(missing_docs)]
    pub success: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub message: std::string::String,

}



impl Default for SetPause_Response {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::SetPause_Response::default())
  }
}

impl rosidl_runtime_rs::Message for SetPause_Response {
  type RmwMsg = super::srv::rmw::SetPause_Response;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        success: msg.success,
        message: msg.message.as_str().into(),
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      success: msg.success,
        message: msg.message.as_str().into(),
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      success: msg.success,
      message: msg.message.to_string(),
    }
  }
}


// Corresponds to mujoco_ros2_control_msgs__srv__StepSimulation_Request

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct StepSimulation_Request {

    // This member is not documented.
    #[allow(missing_docs)]
    pub steps: u32,

}



impl Default for StepSimulation_Request {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::StepSimulation_Request::default())
  }
}

impl rosidl_runtime_rs::Message for StepSimulation_Request {
  type RmwMsg = super::srv::rmw::StepSimulation_Request;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        steps: msg.steps,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      steps: msg.steps,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      steps: msg.steps,
    }
  }
}


// Corresponds to mujoco_ros2_control_msgs__srv__StepSimulation_Response

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct StepSimulation_Response {

    // This member is not documented.
    #[allow(missing_docs)]
    pub success: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub message: std::string::String,

}



impl Default for StepSimulation_Response {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::StepSimulation_Response::default())
  }
}

impl rosidl_runtime_rs::Message for StepSimulation_Response {
  type RmwMsg = super::srv::rmw::StepSimulation_Response;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        success: msg.success,
        message: msg.message.as_str().into(),
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      success: msg.success,
        message: msg.message.as_str().into(),
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      success: msg.success,
      message: msg.message.to_string(),
    }
  }
}


// Corresponds to mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Request

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ApplyExternalWrench_Request {
    /// Array of wrenches to apply simultaneously.
    pub wrenches: super::msg::ExternalWrenchArray,

}



impl Default for ApplyExternalWrench_Request {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::ApplyExternalWrench_Request::default())
  }
}

impl rosidl_runtime_rs::Message for ApplyExternalWrench_Request {
  type RmwMsg = super::srv::rmw::ApplyExternalWrench_Request;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        wrenches: super::msg::ExternalWrenchArray::into_rmw_message(std::borrow::Cow::Owned(msg.wrenches)).into_owned(),
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        wrenches: super::msg::ExternalWrenchArray::into_rmw_message(std::borrow::Cow::Borrowed(&msg.wrenches)).into_owned(),
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      wrenches: super::msg::ExternalWrenchArray::from_rmw_message(msg.wrenches),
    }
  }
}


// Corresponds to mujoco_ros2_control_msgs__srv__ApplyExternalWrench_Response

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ApplyExternalWrench_Response {
    /// True if all wrenches were accepted and scheduled.
    pub success: bool,

    /// Human-readable status message (e.g. error description when success is false).
    pub message: std::string::String,

}



impl Default for ApplyExternalWrench_Response {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::ApplyExternalWrench_Response::default())
  }
}

impl rosidl_runtime_rs::Message for ApplyExternalWrench_Response {
  type RmwMsg = super::srv::rmw::ApplyExternalWrench_Response;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        success: msg.success,
        message: msg.message.as_str().into(),
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      success: msg.success,
        message: msg.message.as_str().into(),
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      success: msg.success,
      message: msg.message.to_string(),
    }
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


