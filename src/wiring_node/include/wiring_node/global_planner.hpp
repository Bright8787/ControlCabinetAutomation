#ifndef GLOBAL_PLANNER_HPP_
#define GLOBAL_PLANNER_HPP_

#include "opw_kinematics/opw_kinematics.h"
#include "opw_kinematics/opw_utilities.h" // for optional checking
#include <array>
#include <string>
#include <vector>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <Eigen/Geometry>
#include <moveit/robot_model/robot_model.h>
#include <moveit/planning_scene_interface/planning_scene_interface.h>
#include <moveit/planning_scene/planning_scene.h>
#include <moveit/planning_scene_monitor/planning_scene_monitor.h>
#include <moveit_msgs/msg/planning_scene.hpp>
#include <rclcpp/logger.hpp>
#include <rclcpp/logging.hpp>
#include <rclcpp/node.hpp>
#include <geometric_shapes/shapes.h>
#include <moveit/collision_detection_fcl/collision_common.h>   
#include <fcl/narrowphase/collision.h>
#include <visualization_msgs/msg/marker_array.hpp>
namespace GlobalPlannerSpace{
    inline opw_kinematics::Parameters<double> makeGP7()
    {
        opw_kinematics::Parameters<double> p;
        p.a1 = 0.040;   // shoulder offset (J1 axis -> J2)
        p.a2 = -0.040;  // elbow offset (J3 -> forearm axis)
        p.b  = 0.000;   // no lateral offset
        p.c1 = 0.330;   // base -> J2 height
        p.c2 = 0.445;   // lower arm (J2 -> J3)
        p.c3 = 0.440;   // forearm (J3 -> wrist centre)
        p.c4 = 0.080;   // wrist centre -> flange (tool0)
        p.offsets          = {0.0, 0.0, -M_PI / 2.0, 0.0, 0.0, M_PI};
        p.sign_corrections = {1, 1, -1, -1, -1, -1};   // URDF axes J3..J6 point the "negative" way
        return p;
    } 
    class GlobalPlanner
    {
    public:

      GlobalPlanner(const rclcpp::Node::SharedPtr &node,
                    moveit::core::RobotModelConstPtr robot_model,
                    const std::string &tcp_link, const std::string &arm_group);
                    
      std::vector<geometry_msgs::msg::PoseStamped> solveCollisionFreeOrientation(
                        const geometry_msgs::msg::PoseStamped &pose,
                        const planning_scene::PlanningSceneConstPtr &scene);
      std::vector<geometry_msgs::msg::PoseStamped> processWiringRoute( const std::vector<geometry_msgs::msg::PoseStamped> &ps_base_link, const geometry_msgs::msg::PoseStamped &center_point);
      std::vector<geometry_msgs::msg::PoseStamped> processWiringRouteOutward( const std::vector<geometry_msgs::msg::PoseStamped> &ps_base_link, const geometry_msgs::msg::PoseStamped &center_point);
      std::vector<geometry_msgs::msg::PoseStamped> solveOrientationOutwards(const geometry_msgs::msg::PoseStamped &pose,
                        const geometry_msgs::msg::PoseStamped &prev_point, const geometry_msgs::msg::PoseStamped &next_point,
                        const planning_scene::PlanningSceneConstPtr &scene, const geometry_msgs::msg::PoseStamped &center_point);
      std::vector<geometry_msgs::msg::PoseStamped> solveCommonOrientation(const std::vector<geometry_msgs::msg::PoseStamped> &poses,
                        const planning_scene::PlanningSceneConstPtr &scene, const bool reverse);

      bool segmentCollides(const Eigen::Vector3d &p1_base, const Eigen::Vector3d &p2_base, double radius,  
                           const planning_scene::PlanningSceneConstPtr &scene, double end_margin = 0.002);

      bool findFreeSecondPoint(const Eigen::Vector3d &p1, const Eigen::Vector3d &p2,
                               double radius,
                               Eigen::Vector3d &p2_out,
                               double max_offset = 0.01,   // metres, ±20 mm sideways
                               double step = 0.0005);       // metres, 0.5 mm steps
      bool findFreeSecondPointAvg(const Eigen::Vector3d &p1, const Eigen::Vector3d &p2,
                               double radius,
                               Eigen::Vector3d &p2_out,
                               double max_offset = 0.01,   // metres, ±20 mm sideways
                               double step = 0.0005);       // metres, 0.5 mm steps
    private:

      rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr sweep_pub_;
      int sweep_vis_count_ = 0;     // one marker set per call, so several segments stay visible
      void visualizeSweep(const Eigen::Vector3d &p1, const Eigen::Vector3d &p2,
                          const Eigen::Vector3d &n, const Eigen::Vector3d &side,
                          const std::vector<Eigen::Vector3d> &collided,
                          bool found, const Eigen::Vector3d &p2_out,
                          double radius, double max_offset);
      void visualizeSweepAvg(const Eigen::Vector3d &p1, const Eigen::Vector3d &p2,
                          const Eigen::Vector3d &n, const Eigen::Vector3d &side,
                          const std::vector<Eigen::Vector3d> &collided,
                          bool found,
                          const Eigen::Vector3d &cand_first, const Eigen::Vector3d &cand_sec,
                          const Eigen::Vector3d &p2_out,
                          double radius, double max_offset);
      std::string arm_group_name;
      rclcpp::Logger logger_ = rclcpp::get_logger("global_planner");
      moveit::core::RobotModelConstPtr robot_model_;
      std::string tcp_link_;
      Eigen::Isometry3d T_tool0_tcp_;                    
      opw_kinematics::Parameters<double> yaskawa_gp7;     
      planning_scene_monitor::PlanningSceneMonitorPtr psm_;

      bool isCollisionFree(const std::array<double, 6> &q,  const planning_scene::PlanningSceneConstPtr &scene);
      bool isValidYaw(const Eigen::Isometry3d &T_base_tool0,
                      const planning_scene::PlanningSceneConstPtr &scene = nullptr);
    
      // void createDecisionGraph();
      // void viterbiSolver();
    };
}

#endif  // GLOBAL_PLANNER_HPP_