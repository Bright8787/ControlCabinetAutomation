#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};



// Corresponds to mujoco_ros2_control_msgs__msg__ExternalWrench
/// Apply an external wrench to a named body/link in the MuJoCo simulation
/// for a given duration.

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ExternalWrench {
    /// Standard ROS header (stamp, frame_id)
    pub header: std_msgs::msg::Header,

    /// Wrench expressed in the world frame.
    ///   frame_id should be the name of the link/body the wrench is applied to (must match the MJCF body name).
    ///   force  [N]   – linear force  (x, y, z)
    ///   torque [N·m] – angular moment (x, y, z)
    pub wrench: geometry_msgs::msg::WrenchStamped,

    /// Point of force application expressed in the body's local frame
    /// (relative to the body frame origin, in metres).
    /// A zero vector applies the force at the body frame origin.
    pub application_point: geometry_msgs::msg::Point,

    /// How long the wrench remains active.
    /// A zero duration applies the wrench for a single simulation step.
    pub duration: builtin_interfaces::msg::Duration,

    /// Optional ramp-down window at the end of the duration over which the wrench
    /// magnitude is linearly scaled from 1.0 to 0.0.  Must be <= duration.
    /// A zero value (default) produces the original abrupt cut-off behaviour.
    pub ramp_down_duration: builtin_interfaces::msg::Duration,

}



impl Default for ExternalWrench {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::ExternalWrench::default())
  }
}

impl rosidl_runtime_rs::Message for ExternalWrench {
  type RmwMsg = super::msg::rmw::ExternalWrench;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        header: std_msgs::msg::Header::into_rmw_message(std::borrow::Cow::Owned(msg.header)).into_owned(),
        wrench: geometry_msgs::msg::WrenchStamped::into_rmw_message(std::borrow::Cow::Owned(msg.wrench)).into_owned(),
        application_point: geometry_msgs::msg::Point::into_rmw_message(std::borrow::Cow::Owned(msg.application_point)).into_owned(),
        duration: builtin_interfaces::msg::Duration::into_rmw_message(std::borrow::Cow::Owned(msg.duration)).into_owned(),
        ramp_down_duration: builtin_interfaces::msg::Duration::into_rmw_message(std::borrow::Cow::Owned(msg.ramp_down_duration)).into_owned(),
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        header: std_msgs::msg::Header::into_rmw_message(std::borrow::Cow::Borrowed(&msg.header)).into_owned(),
        wrench: geometry_msgs::msg::WrenchStamped::into_rmw_message(std::borrow::Cow::Borrowed(&msg.wrench)).into_owned(),
        application_point: geometry_msgs::msg::Point::into_rmw_message(std::borrow::Cow::Borrowed(&msg.application_point)).into_owned(),
        duration: builtin_interfaces::msg::Duration::into_rmw_message(std::borrow::Cow::Borrowed(&msg.duration)).into_owned(),
        ramp_down_duration: builtin_interfaces::msg::Duration::into_rmw_message(std::borrow::Cow::Borrowed(&msg.ramp_down_duration)).into_owned(),
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      header: std_msgs::msg::Header::from_rmw_message(msg.header),
      wrench: geometry_msgs::msg::WrenchStamped::from_rmw_message(msg.wrench),
      application_point: geometry_msgs::msg::Point::from_rmw_message(msg.application_point),
      duration: builtin_interfaces::msg::Duration::from_rmw_message(msg.duration),
      ramp_down_duration: builtin_interfaces::msg::Duration::from_rmw_message(msg.ramp_down_duration),
    }
  }
}


// Corresponds to mujoco_ros2_control_msgs__msg__ExternalWrenchArray
/// Array of external wrenches to apply simultaneously to one or more bodies
/// in the MuJoCo simulation.  Publish this message to apply multiple wrenches
/// in a single update cycle; each entry is processed independently.

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ExternalWrenchArray {
    /// List of wrenches to apply; see ExternalWrench.msg for per-entry fields.
    pub external_wrenches: Vec<super::msg::ExternalWrench>,

}



impl Default for ExternalWrenchArray {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::ExternalWrenchArray::default())
  }
}

impl rosidl_runtime_rs::Message for ExternalWrenchArray {
  type RmwMsg = super::msg::rmw::ExternalWrenchArray;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        external_wrenches: msg.external_wrenches
          .into_iter()
          .map(|elem| super::msg::ExternalWrench::into_rmw_message(std::borrow::Cow::Owned(elem)).into_owned())
          .collect(),
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        external_wrenches: msg.external_wrenches
          .iter()
          .map(|elem| super::msg::ExternalWrench::into_rmw_message(std::borrow::Cow::Borrowed(elem)).into_owned())
          .collect(),
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      external_wrenches: msg.external_wrenches
          .into_iter()
          .map(super::msg::ExternalWrench::from_rmw_message)
          .collect(),
    }
  }
}


