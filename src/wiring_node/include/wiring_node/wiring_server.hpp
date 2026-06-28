#ifndef WIRING_SERVER_HPP_
#define WIRING_SERVER_HPP_

#include "rclcpp/rclcpp.hpp"
#include <std_srvs/srv/set_bool.hpp>
#include <moveit/move_group_interface/move_group_interface.h>
#include <moveit_msgs/msg/display_trajectory.hpp>
#include <moveit_msgs/msg/constraints.hpp>
#include <moveit_msgs/msg/orientation_constraint.hpp>
#include <wiring_node/srv/plan_path.hpp>
#include <moveit/task_constructor/task.h>
#include <moveit/task_constructor/solvers.h>
#include <moveit/task_constructor/stages.h>
#include <memory>

class WiringServer : public rclcpp::Node
{
public:
  explicit WiringServer(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  void init();

private:
  void wireInsertionService(
      const std::shared_ptr<wiring_node::srv::PlanPath::Request> request,
      std::shared_ptr<wiring_node::srv::PlanPath::Response> response);

  void wireRoutingService(
      const std::shared_ptr<wiring_node::srv::PlanPath::Request> request,
  std::shared_ptr<wiring_node::srv::PlanPath::Response> response);

  bool planPath(moveit::planning_interface::MoveGroupInterface::Plan & plan);
  
  bool planCartesianPath(const geometry_msgs::msg::PoseStamped & target_pose,
                         moveit::planning_interface::MoveGroupInterface::Plan & plan);

  void executePath(moveit::planning_interface::MoveGroupInterface::Plan & plan);

  void wireInsertionMTC(const geometry_msgs::msg::PoseStamped & target_pose);

  rclcpp::Service<wiring_node::srv::PlanPath>::SharedPtr wire_insertion_service_;
  rclcpp::Service<wiring_node::srv::PlanPath>::SharedPtr wire_routing_service_;
  rclcpp::Publisher<moveit_msgs::msg::DisplayTrajectory>::SharedPtr display_traj_pub_;

  std::shared_ptr<moveit::planning_interface::MoveGroupInterface> move_group_interface;
  std::shared_ptr<moveit::task_constructor::solvers::PipelinePlanner> pipeline_planner;
  std::shared_ptr<moveit::task_constructor::solvers::CartesianPath> cartesian_planner;
  
  const std::string arm_group_name = "gp8_arm";
  const std::string tool_frame = "tool0";
};

#endif // WIRING_SERVER_HPP_