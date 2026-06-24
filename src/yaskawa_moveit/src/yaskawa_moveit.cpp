#include <memory>

#include <rclcpp/rclcpp.hpp>
#include <moveit/move_group_interface/move_group_interface.h>

int main(int argc, char * argv[])
{
  // Initialize ROS and create the Node
  printf("Start Yaskawa Node\n");
  rclcpp::init(argc, argv);
  auto const node = std::make_shared<rclcpp::Node>(
    "yaskawa_moveit",
    rclcpp::NodeOptions().automatically_declare_parameters_from_overrides(true)
  );

  // Create a ROS logger
  auto const logger = rclcpp::get_logger("yaskawa_moveit");

  // Next step goes here
  // Create the MoveIt MoveGroup Interface
  using moveit::planning_interface::MoveGroupInterface;
  auto move_group_interface = MoveGroupInterface(node, "gp8_arm");
  auto current_pose = move_group_interface.getCurrentPose("tool0");

  RCLCPP_INFO(logger,
              "Current pose: %.3f %.3f %.3f",
              current_pose.pose.position.x,
              current_pose.pose.position.y,
              current_pose.pose.position.z);
              
  // Set a target Pose
  // auto const target_pose = []{
  //   geometry_msgs::msg::Pose msg;
  //   msg.orientation.w = 1.0;
  //   msg.position.x = 0.28;
  //   msg.position.y = -0.2;
  //   msg.position.z = 0.5;
  //   return msg;
  // }();

  // move_group_interface.setPoseTarget(target_pose, "tool0");
  auto target = move_group_interface.getCurrentPose("tool0").pose;

  target.position.x -= 0.1;
  target.position.y -= 0.1;
  target.position.z -= 0.1;

  RCLCPP_INFO(logger,
              "Target pose: %.3f %.3f %.3f",
              target.position.x,
              target.position.y,
              target.position.z);
  move_group_interface.setPoseTarget(target, "tool0");

  // Create a plan to that target pose
  auto const [success, plan] = [&move_group_interface]{
    moveit::planning_interface::MoveGroupInterface::Plan msg;
    auto const ok = static_cast<bool>(move_group_interface.plan(msg));
    return std::make_pair(ok, msg);
  }();

  // Execute the plan
  if(success) {
    move_group_interface.execute(plan);
  } else {
    RCLCPP_ERROR(logger, "Planing failed!");
  }
  // Shutdown ROS
  rclcpp::shutdown();
  return 0;
}