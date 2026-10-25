// #include <Eigen/Geometry>
// #include <geometry_msgs/msg/pose_stamped.hpp>
// #include <moveit_msgs/msg/collision_object.hpp>
// #include <moveit_msgs/msg/planning_scene.hpp>
// #include <moveit_msgs/msg/robot_trajectory.hpp>
// #include <moveit_task_constructor_msgs/msg/solution.hpp>
// #include <trajectory_msgs/msg/joint_trajectory.hpp>
// #include <shape_msgs/msg/mesh.hpp>
// #include <geometric_shapes/shapes.h>
// #include <geometric_shapes/mesh_operations.h>
// #include <geometric_shapes/shape_operations.h>
// #include <tf2_ros/static_transform_broadcaster.h>
// #include <geometry_msgs/msg/transform_stamped.hpp>
// #include <tf2_ros/buffer.h>
// #include <tf2_ros/transform_listener.h>
// #include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
// #include <moveit_visual_tools/moveit_visual_tools.h>
// #include <chrono>
// #include <thread>
// #include <tf2_eigen/tf2_eigen.hpp>   
#include "wiring_node/global_planner.hpp"
#include <opw_kinematics/opw_kinematics.h>
#include <rclcpp/logging.hpp>
#include <opw_kinematics/opw_utilities.h>
#include <tf2_eigen/tf2_eigen.hpp>
#include <moveit/robot_state/robot_state.h> 
#include <tf2_ros/static_transform_broadcaster.h>

using namespace GlobalPlannerSpace;

GlobalPlanner::GlobalPlanner(moveit::core::RobotModelConstPtr robot_model, const std::string &tcp_link, const std::string &arm_group)
  : robot_model_(std::move(robot_model)), tcp_link_(tcp_link), yaskawa_gp7(GlobalPlannerSpace::makeGP7()), arm_group_name(arm_group)
{
 moveit::core::RobotState state(robot_model_);
  state.setToDefaultValues();
  state.update();
  T_tool0_tcp_ = state.getGlobalLinkTransform("tool0").inverse() * state.getGlobalLinkTransform(tcp_link_);
}

bool GlobalPlanner::isCollisionFree(const std::array<double, 6> &q,
                                    const planning_scene::PlanningSceneConstPtr &scene) 
{
  moveit::core::RobotState state = scene->getCurrentState();
//   RCLCPP_INFO(logger_, "current state colliding: %s", scene->isStateColliding(state) ? "YES" : "no");
   
  state.setJointGroupPositions(arm_group_name, q.data());           
  state.update();                                              

  collision_detection::CollisionRequest req;                    
  collision_detection::CollisionResult res;                    
  scene->checkCollision(req, res, state);
  return !res.collision;
}

std::vector<geometry_msgs::msg::PoseStamped> GlobalPlanner::solveCollisionFreeOrientation(
    const geometry_msgs::msg::PoseStamped &pose,
    const planning_scene::PlanningSceneConstPtr &scene)
{
  std::vector<geometry_msgs::msg::PoseStamped> result;

  Eigen::Isometry3d T_base_tcp_nominal;
  tf2::fromMsg(pose.pose, T_base_tcp_nominal);
  const auto *jmg = robot_model_->getJointModelGroup(arm_group_name);

  for (double yaw_deg = 0.0; yaw_deg < 360.0; yaw_deg += 10.0)
  {
    const double yaw = yaw_deg * M_PI / 180.0;
    const Eigen::Isometry3d T_base_tcp_yaw = T_base_tcp_nominal * Eigen::AngleAxisd(yaw, Eigen::Vector3d::UnitZ());
    const Eigen::Isometry3d T_base_tool0 = T_base_tcp_yaw * T_tool0_tcp_.inverse();

    bool valid = false;
    // RCLCPP_INFO(logger_, "%zu valid TCP orientations before filtering ", opw_kinematics::inverse(yaskawa_gp7, T_base_tool0).size());
    for (auto s : opw_kinematics::inverse(yaskawa_gp7, T_base_tool0))
    {
      if (!opw_kinematics::isValid(s))
        continue;
      opw_kinematics::harmonizeTowardZero(s);
      valid = false;
      bool in_limits = false;
      for (double k : {0.0, 2.0 * M_PI, -2.0 * M_PI})
      {
        std::array<double, 6> q = s;
        q[5] += k;
        if (jmg->satisfiesPositionBounds(q.data())) { in_limits = true;}
      }

      if (in_limits && isCollisionFree(s, scene)) { valid = true; }
    //   if (isCollisionFree(s, scene)) { valid = true; }
      if (valid)
      {
          geometry_msgs::msg::PoseStamped p;
          p.header = pose.header;                 // same frame (base_link) and stamp as the input
          p.pose = tf2::toMsg(T_base_tcp_yaw);    // Eigen::Isometry3d -> geometry_msgs::msg::Pose
          result.push_back(p);
      }
    }
  }

  RCLCPP_INFO(logger_, "%zu valid TCP orientations", result.size());
  return result;
}


// void GlobalPlanner::createDecisionGraph();
// void GlobalPlanner::viterbiSolver();