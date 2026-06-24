#include <memory>
#include <thread>

#include <rclcpp/rclcpp.hpp>
#include <moveit/move_group_interface/move_group_interface.h>

int main(int argc, char * argv[])
{
  // Initialize ROS and create the Node
  printf("Start Yaskawa Node\n");
  rclcpp::init(argc, argv);
  auto const node = std::make_shared<rclcpp::Node>(
    "yaskawa_task",
    rclcpp::NodeOptions().automatically_declare_parameters_from_overrides(true)
  );

  // Create a ROS logger
  auto const logger = rclcpp::get_logger("yaskawa_task");

  // Spin the node in a separate thread so the CurrentStateMonitor
  // actually receives /joint_states callbacks. MUST happen before
  // MoveGroupInterface is constructed / used.
  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(node);
  std::thread spinner([&executor]() { executor.spin(); });

  // Create the MoveIt MoveGroup Interface
  using moveit::planning_interface::MoveGroupInterface;
  auto move_group_interface = MoveGroupInterface(node, "gp8_arm");

  // Give the CurrentStateMonitor a moment to receive the first
  // /joint_states message before querying it.
  rclcpp::sleep_for(std::chrono::milliseconds(500));

  auto current_pose = move_group_interface.getCurrentPose();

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

  // Shutdown ROS
  rclcpp::shutdown();
  spinner.join();   // wait for the spin thread to exit cleanly after shutdown
  return 0;
}