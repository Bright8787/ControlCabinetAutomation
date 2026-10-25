#ifndef GLOBAL_PLANNER_HPP_
#define GLOBAL_PLANNER_HPP_

#include "opw_kinematics/opw_kinematics.h"
#include "opw_kinematics/opw_utilities.h" // for optional checking
#include <array>
#include <string>
#include <vector>
#include <Eigen/Geometry>
#include <moveit/robot_model/robot_model.h>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <moveit/planning_scene_interface/planning_scene_interface.h>
#include <moveit/planning_scene/planning_scene.h>
#include <rclcpp/logger.hpp>
#include <rclcpp/logging.hpp>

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
      GlobalPlanner(moveit::core::RobotModelConstPtr robot_model,
                    const std::string &tcp_link, const std::string &arm_group);
                    
      std::vector<geometry_msgs::msg::PoseStamped> solveCollisionFreeOrientation(
                        const geometry_msgs::msg::PoseStamped &pose,
                        const planning_scene::PlanningSceneConstPtr &scene);
    
    private:
    
      std::string arm_group_name;
      rclcpp::Logger logger_ = rclcpp::get_logger("global_planner");
      moveit::core::RobotModelConstPtr robot_model_;
      std::string tcp_link_;
      Eigen::Isometry3d T_tool0_tcp_;                    
      opw_kinematics::Parameters<double> yaskawa_gp7;     
    
      bool isCollisionFree(const std::array<double, 6> &q,  const planning_scene::PlanningSceneConstPtr &scene);
    
      // void createDecisionGraph();
      // void viterbiSolver();
    };
}


#endif  // GLOBAL_PLANNER_HPP_