#ifndef WIRING_SERVER_HPP_
#define WIRING_SERVER_HPP_

#include "rclcpp/rclcpp.hpp"
#include <std_srvs/srv/set_bool.hpp>
#include <moveit/move_group_interface/move_group_interface.h>
#include <moveit/planning_scene_interface/planning_scene_interface.h>
#include <moveit_msgs/msg/display_trajectory.hpp>
#include <moveit_msgs/msg/robot_trajectory.hpp>
#include <moveit_msgs/msg/constraints.hpp>
#include <moveit_task_constructor_msgs/msg/solution.hpp>
#include <moveit_msgs/msg/orientation_constraint.hpp>
#include <wiring_node/srv/plan_path.hpp>
#include <wiring_node/srv/wire_insert.hpp>
#include <moveit/task_constructor/task.h>
#include <moveit/task_constructor/solvers.h>
#include <moveit/task_constructor/stages.h>
#include <moveit_visual_tools/moveit_visual_tools.h>
#include <tf2_ros/static_transform_broadcaster.h>
#include <tf2_ros/buffer.h>
#include <tf2_ros/transform_listener.h>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <memory>
#include "wiring_node/global_planner.hpp"
#include <moveit_msgs/msg/planning_scene.hpp>

class WiringServer : public rclcpp::Node
{
public:
  explicit WiringServer(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  void init();
  std::shared_ptr<moveit::planning_interface::MoveGroupInterface> move_group_interface;

private:
  void wireInsertionService(
      const std::shared_ptr<wiring_node::srv::WireInsert::Request> request,
      std::shared_ptr<wiring_node::srv::WireInsert::Response> response);

  void wireRoutingService(
      const std::shared_ptr<wiring_node::srv::PlanPath::Request> request,
  std::shared_ptr<wiring_node::srv::PlanPath::Response> response);

  bool planPath(moveit::planning_interface::MoveGroupInterface::Plan & plan);
  
  bool planCartesianPath(const geometry_msgs::msg::PoseStamped & target_pose,
                         moveit::planning_interface::MoveGroupInterface::Plan & plan);

  void executePath(moveit::planning_interface::MoveGroupInterface::Plan & plan);

  moveit_task_constructor_msgs::msg::Solution wireInsertionMTC( std::vector<geometry_msgs::msg::PoseStamped> & target_pose, bool isStart);
  moveit_task_constructor_msgs::msg::Solution wireRoutingServiceMTC( std::vector<geometry_msgs::msg::PoseStamped> & target_poses);

  // Run forward kinematics over every waypoint of an MTC solution and return the
  // corresponding sequence of TCP poses, expressed in the planning frame.
  std::vector<wiring_node::msg::StagePoses> convertJointTrajToPoseTraj(
    const moveit_task_constructor_msgs::msg::Solution &solution,
    const std::string &target_frame);

  // Draw the end-effector path of an MTC solution in RViz via MoveItVisualTools.
  void visualizeSolution(const std::vector<wiring_node::msg::StagePoses> &stage_poses ,const std::string &label);
  void visualizePath( const std::vector<geometry_msgs::msg::PoseStamped> &poses ,const std::string &label);
  void visualizeConstraints(const moveit_msgs::msg::Constraints &c, const std::string &label, size_t id);

  void addObjectToScene(const geometry_msgs::msg::PoseStamped & target_pose, const std::string &object_id, const std::string &object_path);
  void addCeilingToScene(const geometry_msgs::msg::PoseStamped & target_pose, const std::string &object_id);
 
  std::unique_ptr<moveit::task_constructor::Stage> makeYawCandidates(
      const std::string &name,
      const geometry_msgs::msg::PoseStamped &pose,
      const std::vector<double> &yaws_deg,
      moveit::task_constructor::Stage *monitored);

  geometry_msgs::msg::TransformStamped transformFrameToBaseLink(const std::string &object_frame);
  geometry_msgs::msg::TransformStamped transformFrameXToFrameY(const std::string &object_frame_ref, const std::string &object_frame);
  std::vector<geometry_msgs::msg::PoseStamped> insertIntermediatePoints(
      const geometry_msgs::msg::PoseStamped &a, const geometry_msgs::msg::PoseStamped &b, int n);

  std::vector<geometry_msgs::msg::PoseStamped> adjustWayPoints(const std::vector<geometry_msgs::msg::PoseStamped> &pose_in_cabinet_frame_request);

  void findTCPPoseFromFlange();
  rclcpp::Service<wiring_node::srv::WireInsert>::SharedPtr wire_insertion_service_;
  rclcpp::Service<wiring_node::srv::PlanPath>::SharedPtr wire_routing_service_;
  rclcpp::Publisher<moveit_msgs::msg::DisplayTrajectory>::SharedPtr display_traj_pub_;

  std::shared_ptr<moveit::task_constructor::solvers::PipelinePlanner> pipeline_planner;
  std::shared_ptr<moveit::task_constructor::solvers::CartesianPath> cartesian_planner;
  const std::string arm_group_name = "gp7_arm";
  const std::string tcp = "tcp";
  std::string frame_id;
  std::string base_link_frame_id;
  int stage_nr;
  std::shared_ptr<tf2_ros::StaticTransformBroadcaster> tf_broadcaster_;
  std::shared_ptr<tf2_ros::Buffer> tf_buffer_;
  std::shared_ptr<tf2_ros::TransformListener> tf_listener_;
  geometry_msgs::msg::TransformStamped transformCabinetFrame;
  
  std::unique_ptr<GlobalPlannerSpace::GlobalPlanner> global_planner_;

  std::shared_ptr<moveit_visual_tools::MoveItVisualTools> visual_tools_solution_;
  std::shared_ptr<moveit_visual_tools::MoveItVisualTools> visual_tools_path_;

};

#endif // WIRING_SERVER_HPP_