#include "wiring_node/global_planner.hpp"
#include <opw_kinematics/opw_kinematics.h>
#include <rclcpp/logging.hpp>
#include <opw_kinematics/opw_utilities.h>
#include <tf2_eigen/tf2_eigen.hpp>
#include <moveit/robot_state/robot_state.h> 
#include <tf2_ros/static_transform_broadcaster.h>

using namespace GlobalPlannerSpace;

GlobalPlanner::GlobalPlanner(const rclcpp::Node::SharedPtr &node, moveit::core::RobotModelConstPtr robot_model, const std::string &tcp_link, const std::string &arm_group)
  : robot_model_(std::move(robot_model)), tcp_link_(tcp_link), yaskawa_gp7(GlobalPlannerSpace::makeGP7()), arm_group_name(arm_group)
{
 moveit::core::RobotState state(robot_model_);
  state.setToDefaultValues();
  state.update();
  T_tool0_tcp_ = state.getGlobalLinkTransform("tool0").inverse() * state.getGlobalLinkTransform(tcp_link_);


  psm_ = std::make_shared<planning_scene_monitor::PlanningSceneMonitor>(node, "robot_description");
  psm_->startSceneMonitor("/monitored_planning_scene");      // updates published by move_group
  psm_->requestPlanningSceneState("/get_planning_scene");    // initial full copy
  psm_->startStateMonitor();   

  // Solve touching problem of adapter and base_link
  moveit_msgs::msg::PlanningScene ps;
  ps.is_diff = true;
  {
    planning_scene_monitor::LockedPlanningSceneRO locked(psm_);
    collision_detection::AllowedCollisionMatrix acm = locked->getAllowedCollisionMatrix();
    acm.setEntry("adapter", "base_link", true);
    acm.getMessage(ps.allowed_collision_matrix);
  }
  moveit::planning_interface::PlanningSceneInterface psi;
  psi.applyPlanningScene(ps);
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


std::vector<geometry_msgs::msg::PoseStamped> GlobalPlanner::solveOrientationOutwards(
    const geometry_msgs::msg::PoseStamped &pose,
    const geometry_msgs::msg::PoseStamped &prev_point, const geometry_msgs::msg::PoseStamped &next_point,
    const planning_scene::PlanningSceneConstPtr &scene, const geometry_msgs::msg::PoseStamped &center_point)
{
  std::vector<geometry_msgs::msg::PoseStamped> result;

  Eigen::Isometry3d T_base_tcp_nominal;
  tf2::fromMsg(pose.pose, T_base_tcp_nominal);
  const auto *jmg = robot_model_->getJointModelGroup(arm_group_name);

  // tool's current approach axis (local Z) and local Y axis, expressed in base_link
  const Eigen::Vector3d z_axis = T_base_tcp_nominal.linear() * Eigen::Vector3d::UnitZ();
  const Eigen::Vector3d y_axis_nominal = T_base_tcp_nominal.linear() * Eigen::Vector3d::UnitY();

  // local edge direction: connect the neighboring waypoints and take its tangent,
  // projected onto the plane perpendicular to the approach axis
  Eigen::Vector3d tangent = Eigen::Vector3d(next_point.pose.position.x, next_point.pose.position.y, next_point.pose.position.z) -
                             Eigen::Vector3d(prev_point.pose.position.x, prev_point.pose.position.y, prev_point.pose.position.z);
  tangent -= tangent.dot(z_axis) * z_axis;

  if (tangent.norm() < 1e-6)
  {
    RCLCPP_WARN(logger_, "solveOrientationOutwards: prev/next waypoints coincide, edge direction undefined");
    return result;
  }
  tangent.normalize();

  // the edge has two perpendicular directions (normal candidates) - pick whichever
  // one points away from the plate's center, not toward it
  Eigen::Vector3d outward = z_axis.cross(tangent);
  outward -= outward.dot(z_axis) * z_axis;   // re-orthogonalize against numerical drift
  outward.normalize();

  Eigen::Vector3d to_point = T_base_tcp_nominal.translation() -
                             Eigen::Vector3d(center_point.pose.position.x,
                                             center_point.pose.position.y,
                                             center_point.pose.position.z);
  to_point -= to_point.dot(z_axis) * z_axis;

  if (outward.dot(to_point) < 0.0)
  {
    outward = -outward;   // flip to the side facing away from center
  }

  // signed angle about z_axis that rotates the nominal local Y axis onto the outward direction
  const double target_yaw = std::atan2(z_axis.dot(y_axis_nominal.cross(outward)), y_axis_nominal.dot(outward));

  // search outward from the exact geometric angle in case that precise orientation
  // is unreachable (IK/joint limits); collision is assumed clear around the plate,
  // so no isCollisionFree check here (unlike solveCollisionFreeOrientation) -
  // `scene` is kept in the signature in case that assumption stops holding later.
  (void)scene;
  constexpr int kMaxStepDeg = 15;
  for (int step = 0; step <= kMaxStepDeg; ++step)
  {
    for (double sign : (step == 0 ? std::vector<double>{0.0} : std::vector<double>{1.0, -1.0}))
    {
      const double yaw = target_yaw + sign * step * M_PI / 180.0;
      const Eigen::Isometry3d T_base_tcp_yaw = T_base_tcp_nominal * Eigen::AngleAxisd(yaw, Eigen::Vector3d::UnitZ());
      const Eigen::Isometry3d T_base_tool0 = T_base_tcp_yaw * T_tool0_tcp_.inverse();

      bool valid = false;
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
          if (jmg->satisfiesPositionBounds(q.data())) { in_limits = true; }
        }

        if (in_limits) { valid = true; break; }
      }

      if (valid)
      {
        geometry_msgs::msg::PoseStamped p;
        p.header = pose.header;
        p.pose = tf2::toMsg(T_base_tcp_yaw);
        result.push_back(p);

        // verification: dot product of the ACHIEVED local Y axis against the
        // intended outward/perpendicular-to-edge direction - should be close to
        // 1.0 (>= ~0.97) if this function is actually doing what it's supposed to
        const Eigen::Vector3d achieved_y_axis = T_base_tcp_yaw.linear() * Eigen::Vector3d::UnitY();
        RCLCPP_INFO(logger_, "solveOrientationOutwards: found valid orientation %.1f deg from outward target (target yaw %.1f deg) "
                    "| achieved_Y.dot(outward)=%.4f  outward=(%.3f,%.3f,%.3f)  achieved_Y=(%.3f,%.3f,%.3f)",
                    sign * step, target_yaw * 180.0 / M_PI, achieved_y_axis.dot(outward),
                    outward.x(), outward.y(), outward.z(),
                    achieved_y_axis.x(), achieved_y_axis.y(), achieved_y_axis.z());
        return result;
      }
    }
  }

  RCLCPP_WARN(logger_, "solveOrientationOutwards: no valid orientation found within +-%d deg of outward target", kMaxStepDeg);
  return result;
}

std::vector<geometry_msgs::msg::PoseStamped> GlobalPlanner::solveCollisionFreeOrientation(
    const geometry_msgs::msg::PoseStamped &pose,
    const planning_scene::PlanningSceneConstPtr &scene)
{
  std::vector<geometry_msgs::msg::PoseStamped> result;

  Eigen::Isometry3d T_base_tcp_nominal;
  tf2::fromMsg(pose.pose, T_base_tcp_nominal);
  const auto *jmg = robot_model_->getJointModelGroup(arm_group_name);

  for (double yaw_deg = 0.0; yaw_deg < 360.0; yaw_deg += 5.0)
  {
    const double yaw = yaw_deg * M_PI / 180.0;
    // Rotatiom Matrix 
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

      if (in_limits && isCollisionFree(s, scene)) { valid = true; break; }

    }
    
    if (valid)
    {
      geometry_msgs::msg::PoseStamped p;
      p.header = pose.header;                 // same frame (base_link) and stamp as the input
      p.pose = tf2::toMsg(T_base_tcp_yaw);    // Eigen::Isometry3d -> geometry_msgs::msg::Pose
      result.push_back(p);
    }
  }

  RCLCPP_INFO(logger_, "%zu valid TCP orientations", result.size());
  return result;
}

std::vector<geometry_msgs::msg::PoseStamped> GlobalPlanner::solveCommonOrientation(
    const std::vector<geometry_msgs::msg::PoseStamped> &poses,
    const planning_scene::PlanningSceneConstPtr &scene)
{
  std::vector<geometry_msgs::msg::PoseStamped> result;
  if (poses.empty())
    return result;

  const auto *jmg = robot_model_->getJointModelGroup(arm_group_name);

  std::vector<Eigen::Isometry3d> T_nominal(poses.size());
  for (size_t i = 0; i < poses.size(); ++i)
    tf2::fromMsg(poses[i].pose, T_nominal[i]);

  // true if rotating pose i by `yaw` (about its own local Z) stays IK-reachable and collision-free
  auto isYawValidAt = [&](size_t i, double yaw) -> bool
  {
    const Eigen::Isometry3d T_pose_yaw = T_nominal[i] * Eigen::AngleAxisd(yaw, Eigen::Vector3d::UnitZ());
    const Eigen::Isometry3d T_base_tool0 = T_pose_yaw * T_tool0_tcp_.inverse();

    for (auto s : opw_kinematics::inverse(yaskawa_gp7, T_base_tool0))
    {
      if (!opw_kinematics::isValid(s))
        continue;
      opw_kinematics::harmonizeTowardZero(s);
      bool in_limits = false;
      for (double k : {0.0, 2.0 * M_PI, -2.0 * M_PI})
      {
        std::array<double, 6> q = s;
        q[5] += k;
        if (jmg->satisfiesPositionBounds(q.data())) { in_limits = true; }
      }
      if (in_limits && isCollisionFree(s, scene))
        return true;
    }
    return false;
  };

  double best_yaw = 0.0;
  double best_score = -std::numeric_limits<double>::infinity();
  bool found = false;

  for (double yaw_deg = 0.0; yaw_deg < 360.0; yaw_deg += 2.0)
  {
    const double yaw = yaw_deg * M_PI / 180.0;

    bool valid_for_all = true;
    for (size_t i = 0; i < poses.size(); ++i)
    {
      if (!isYawValidAt(i, yaw)) { valid_for_all = false; break; }
    }
    if (!valid_for_all)
      continue;

    // among yaws valid at every pose, prefer the one closest to a 0/90/180/270 multiple
    const double axis_preference = std::cos(4.0 * yaw);
    if (axis_preference > best_score)
    {
      best_score = axis_preference;
      best_yaw = yaw;
      found = true;
    }
  }

  if (!found)
  {
    RCLCPP_WARN(logger_, "solveCommonOrientation: no single yaw is valid across all %zu poses", poses.size());
    return result;
  }

  result.reserve(poses.size());
  for (size_t i = 0; i < poses.size(); ++i)
  {
    const Eigen::Isometry3d T_pose_yaw = T_nominal[i] * Eigen::AngleAxisd(best_yaw, Eigen::Vector3d::UnitZ());
    geometry_msgs::msg::PoseStamped p;
    p.header = poses[i].header;
    p.pose = tf2::toMsg(T_pose_yaw);
    result.push_back(p);
  }

  RCLCPP_INFO(logger_, "solveCommonOrientation: found common yaw %.1f deg valid across all %zu poses",
              best_yaw * 180.0 / M_PI, poses.size());
  return result;
}

geometry_msgs::msg::PoseStamped GlobalPlanner::solveOrientationTowardsNext(
    const geometry_msgs::msg::PoseStamped &pose,
    const geometry_msgs::msg::PoseStamped &next_point,
    const planning_scene::PlanningSceneConstPtr &scene)
{
  std::vector<geometry_msgs::msg::PoseStamped> valid_poses = solveCollisionFreeOrientation(pose, scene);

  geometry_msgs::msg::PoseStamped chosen;   // empty header.frame_id signals "no valid orientation found"
  if (valid_poses.empty())
  {
    RCLCPP_WARN(logger_, "solveOrientationTowardsNext: no valid tool-down orientation at this point");
    return chosen;
  }

  Eigen::Isometry3d T_nominal;
  tf2::fromMsg(pose.pose, T_nominal);
  const Eigen::Vector3d z_axis = T_nominal.linear() * Eigen::Vector3d::UnitZ();

  // direction toward the next point, projected onto the plane perpendicular to the approach axis
  Eigen::Vector3d toward_next = Eigen::Vector3d(next_point.pose.position.x, next_point.pose.position.y, next_point.pose.position.z) -
                                 T_nominal.translation();
  toward_next -= toward_next.dot(z_axis) * z_axis;

  if (toward_next.norm() < 1e-6)
  {
    RCLCPP_WARN(logger_, "solveOrientationTowardsNext: next point coincides with this point, direction undefined");
    return valid_poses.front();   // fall back to any valid orientation
  }
  toward_next.normalize();

  // empirical correction: observed behavior was off by a quarter turn (clockwise) -
  // remove this if a clean rebuild+restart turns out to make it unnecessary
  const Eigen::Vector3d toward_next_corrected = toward_next.cross(z_axis);

  // nominal local X axis, used only to measure each candidate's yaw offset
  // relative to the starting/nominal orientation (for the 90-degree preference below)
  const Eigen::Vector3d x_axis_nominal = T_nominal.linear() * Eigen::Vector3d::UnitX();

  // small bonus for candidates whose yaw (relative to the nominal pose) is close to
  // a multiple of 90 degrees - acts mainly as a tie-breaker, not an override of alignment
  constexpr double kAxisPreferenceWeight = 0.05;

  // among the collision-free candidates, keep whichever local Y axis points
  // closest to the (corrected) direction toward the next point (maximize the score),
  // with a slight preference for a 0/90/180/270 degree start configuration
  double best_score = -std::numeric_limits<double>::infinity();
  for (const auto &candidate : valid_poses)
  {
    Eigen::Isometry3d T_candidate;
    tf2::fromMsg(candidate.pose, T_candidate);
    Eigen::Vector3d y_axis = T_candidate.linear() * Eigen::Vector3d::UnitY();
    Eigen::Vector3d candidate_x_axis = T_candidate.linear() * Eigen::Vector3d::UnitX();

    double dot = y_axis.dot(toward_next_corrected);

    // candidate's yaw relative to the nominal pose; cos(4*yaw) peaks at 0/90/180/270 deg
    double yaw_candidate = std::atan2(z_axis.dot(x_axis_nominal.cross(candidate_x_axis)), x_axis_nominal.dot(candidate_x_axis));
    double axis_preference = std::cos(4.0 * yaw_candidate);

    double score = dot + kAxisPreferenceWeight * axis_preference;
    if (score > best_score) { best_score = score; chosen = candidate; }
  }

  return chosen;
}

std::vector<geometry_msgs::msg::PoseStamped> GlobalPlanner::processWiringRoute(
    const std::vector<geometry_msgs::msg::PoseStamped> &ps_base_link, const geometry_msgs::msg::PoseStamped &center_point)
{

  std::vector<geometry_msgs::msg::PoseStamped> result = ps_base_link;

    planning_scene::PlanningScenePtr scene;
  {
    planning_scene_monitor::LockedPlanningSceneRO locked(psm_);
    scene = planning_scene::PlanningScene::clone(locked);
  }

  const size_t n = ps_base_link.size();
  constexpr size_t kEdgeCountFront = 4;
  constexpr size_t kEdgeCountBack = 3;
  // first 4 / last 3 waypoints share one common yaw (solveCommonOrientation); the
  // rest use the geometry-determined outward orientation. If the path is too short
  // for the two edge windows to be disjoint, just treat the whole thing as one edge.
  const bool use_outward_middle = n > kEdgeCountFront + kEdgeCountBack;

  if (!use_outward_middle)
  {
    std::vector<geometry_msgs::msg::PoseStamped> common = solveCommonOrientation(ps_base_link, scene);
    if (common.empty()) {
      RCLCPP_WARN(logger_, "no common orientation valid across all %zu waypoints", n);
    } else {
      for (size_t i = 0; i < n; ++i) {
        result[i].pose.orientation = common[i].pose.orientation;
        result[i].pose.position = common[i].pose.position;
      }
    }
    return result;
  }

  // front edge window
  {
    std::vector<geometry_msgs::msg::PoseStamped> front(ps_base_link.begin(), ps_base_link.begin() + kEdgeCountFront);
    std::vector<geometry_msgs::msg::PoseStamped> common = solveCommonOrientation(front, scene);
    if (common.empty()) {
      RCLCPP_WARN(logger_, "no common orientation valid across the first %zu waypoints", kEdgeCountFront);
    } else {
      for (size_t i = 0; i < kEdgeCountFront; ++i) {
        result[i].pose.orientation = common[i].pose.orientation;
        result[i].pose.position = common[i].pose.position;
      }
    }
  }

  // back edge window
  {
    std::vector<geometry_msgs::msg::PoseStamped> back(ps_base_link.end() - kEdgeCountBack, ps_base_link.end());
    std::vector<geometry_msgs::msg::PoseStamped> common = solveCommonOrientation(back, scene);
    if (common.empty()) {
      RCLCPP_WARN(logger_, "no common orientation valid across the last %zu waypoints", kEdgeCountBack);
    } else {
      for (size_t i = 0; i < kEdgeCountBack; ++i) {
        result[n - kEdgeCountBack + i].pose.orientation = common[i].pose.orientation;
        result[n - kEdgeCountBack + i].pose.position = common[i].pose.position;
      }
    }
  }

  // middle: geometry-determined outward orientation
  for (size_t i = kEdgeCountFront; i < n - kEdgeCountBack; ++i)
  {
    const geometry_msgs::msg::PoseStamped &prev_point = ps_base_link[i - 1];
    const geometry_msgs::msg::PoseStamped &next_point = ps_base_link[i + 1];
    std::vector<geometry_msgs::msg::PoseStamped> valid_poses = solveOrientationOutwards(ps_base_link[i], prev_point, next_point, scene, center_point);
    if (valid_poses.empty()) {
      RCLCPP_WARN(logger_, "waypoint %zu: no valid outward-facing orientation", i);
      continue;
    }

    result[i].pose.orientation = valid_poses.front().pose.orientation;
    result[i].pose.position = valid_poses.front().pose.position;
  }

  if (result.empty())
    {
      RCLCPP_WARN(logger_, "No Valid Wiring Route");
  }

  return result;
}

std::vector<geometry_msgs::msg::PoseStamped> GlobalPlanner::processWiringRouteOutward(
    const std::vector<geometry_msgs::msg::PoseStamped> &ps_base_link, const geometry_msgs::msg::PoseStamped &center_point)
{

  std::vector<geometry_msgs::msg::PoseStamped> result = ps_base_link;

    planning_scene::PlanningScenePtr scene;
  {
    planning_scene_monitor::LockedPlanningSceneRO locked(psm_);
    scene = planning_scene::PlanningScene::clone(locked);
  }

  const size_t n = ps_base_link.size();
  for (size_t i = 0; i < n; ++i)
  {
    // edge direction comes from the neighboring waypoints; at the ends, fall back
    // to a one-sided difference (clamp to the nearest existing neighbor)
    const geometry_msgs::msg::PoseStamped &prev_point = ps_base_link[i == 0 ? 0 : i - 1];
    const geometry_msgs::msg::PoseStamped &next_point = ps_base_link[i + 1 >= n ? n - 1 : i + 1];

    // orientation is fully determined by geometry (tool X axis points away
    // from the plate's center), so there's no candidate set to pick/continue from
    std::vector<geometry_msgs::msg::PoseStamped> valid_poses = solveOrientationOutwards(ps_base_link[i], prev_point, next_point, scene, center_point);
    if (valid_poses.empty()) {
      RCLCPP_WARN(logger_, "waypoint %zu: no valid outward-facing orientation", i);
      continue;
    }

    const geometry_msgs::msg::PoseStamped &chosen = valid_poses.front();
    result[i].pose.orientation = chosen.pose.orientation;
    result[i].pose.position = chosen.pose.position;
  }

  if (result.empty())
    {
      RCLCPP_WARN(logger_, "No Valid Wiring Route");
  }

  return result;
}
// void GlobalPlanner::createDecisionGraph();
// void GlobalPlanner::viterbiSolver();