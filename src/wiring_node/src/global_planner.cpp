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
  sweep_pub_ = node->create_publisher<visualization_msgs::msg::MarkerArray>(
      "free_point_sweep", rclcpp::QoS(1).transient_local());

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

// IK-reachable within joint limits; if a scene is given, also collision-free
bool GlobalPlanner::isValidYaw(const Eigen::Isometry3d &T_base_tool0,
                               const planning_scene::PlanningSceneConstPtr &scene)
{
  const auto *jmg = robot_model_->getJointModelGroup(arm_group_name);

  for (auto s : opw_kinematics::inverse(yaskawa_gp7, T_base_tool0))
  {
    if (!opw_kinematics::isValid(s))
      continue;
    opw_kinematics::harmonizeTowardZero(s);
    if (!jmg->satisfiesPositionBounds(s.data()))
      continue;
    if (!scene || isCollisionFree(s, scene))
      return true;
  }
  return false;
}

std::vector<geometry_msgs::msg::PoseStamped> GlobalPlanner::solveOrientationOutwards(
    const geometry_msgs::msg::PoseStamped &pose,
    const geometry_msgs::msg::PoseStamped &prev_point, const geometry_msgs::msg::PoseStamped &next_point,
    const planning_scene::PlanningSceneConstPtr &scene, const geometry_msgs::msg::PoseStamped &center_point)
{
  std::vector<geometry_msgs::msg::PoseStamped> result;

  Eigen::Isometry3d T_base_tcp_nominal;
  tf2::fromMsg(pose.pose, T_base_tcp_nominal);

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
        
        if (isValidYaw(T_base_tool0, scene))
        {
          geometry_msgs::msg::PoseStamped p;
          p.header = pose.header;
          p.pose = tf2::toMsg(T_base_tcp_yaw);
          result.push_back(p);
          // verification: dot product of the ACHIEVED local Y axis against the
          // intended outward/perpendicular-to-edge direction - should be close to
          // 1.0 (>= ~0.97) if this function is actually doing what it's supposed to
          const Eigen::Vector3d achieved_y_axis = T_base_tcp_yaw.linear() * Eigen::Vector3d::UnitY();
          
          return result;
        }
      }
    }

  RCLCPP_WARN(logger_, "solveOrientationOutwards: no valid orientation within +-%d deg of outward target, "
              "falling back to Y towards the next point", kMaxStepDeg);

  // target collides: pick the collision-free yaw whose Y axis points most towards the next point
    Eigen::Vector3d toward_next = Eigen::Vector3d(next_point.pose.position.x, next_point.pose.position.y, next_point.pose.position.z) -
                                  T_base_tcp_nominal.translation();
    toward_next -= toward_next.dot(z_axis) * z_axis;          // only the sideways part
    const bool has_direction = toward_next.norm() > 1e-6;

    if (has_direction)
      toward_next.normalize();
    else
      RCLCPP_WARN(logger_, "solveOrientationOutwards: next point directly above/below, no preferred direction");

    double best_yaw = 0.0;
    double best_score = -std::numeric_limits<double>::infinity();
    bool found = false;

    for (double yaw_deg = 0.0; yaw_deg < 360.0; yaw_deg += 2.0)
    {
      const double yaw = yaw_deg * M_PI / 180.0;
      const Eigen::Isometry3d T_pose_yaw = T_base_tcp_nominal * Eigen::AngleAxisd(yaw, Eigen::Vector3d::UnitZ());
      const Eigen::Isometry3d T_base_tool0 = T_pose_yaw * T_tool0_tcp_.inverse();

      if (!isValidYaw(T_base_tool0, scene))      // IK + limits + collision
        continue;

      // 1 = Y points exactly at the next point, -1 = exactly away from it
      double score = 0.0;
      if (has_direction)
      {
        const Eigen::Vector3d y_axis = T_pose_yaw.linear() * Eigen::Vector3d::UnitY();
        score = 1.0 - std::abs(y_axis.dot(toward_next));
        // tie-break: among equally perpendicular yaws prefer the one closest to the outward target
        score += 1e-3 * std::cos(yaw - target_yaw);
      }
      if (score > best_score)
      {
        best_score = score;
        best_yaw = yaw;
        found = true;
      }
    }

    if (!found)
    {
      RCLCPP_WARN(logger_, "solveOrientationOutwards: no collision-free orientation at this point");
      return result;
    }

    geometry_msgs::msg::PoseStamped p;
    p.header = pose.header;
    p.pose = tf2::toMsg(T_base_tcp_nominal * Eigen::AngleAxisd(best_yaw, Eigen::Vector3d::UnitZ()));
    result.push_back(p);

    RCLCPP_INFO(logger_, "solveOrientationOutwards: target collides, fallback yaw %.1f deg (Y.dot(toward_next) = %.3f)",
                best_yaw * 180.0 / M_PI, best_score);

    return result;
}

std::vector<geometry_msgs::msg::PoseStamped> GlobalPlanner::solveCollisionFreeOrientation(
    const geometry_msgs::msg::PoseStamped &pose,
    const planning_scene::PlanningSceneConstPtr &scene)
{
  std::vector<geometry_msgs::msg::PoseStamped> result;

  Eigen::Isometry3d T_base_tcp_nominal;
  tf2::fromMsg(pose.pose, T_base_tcp_nominal);

  for (double yaw_deg = 0.0; yaw_deg < 360.0; yaw_deg += 5.0)
  {
    const double yaw = yaw_deg * M_PI / 180.0;
    // Rotatiom Matrix 
    const Eigen::Isometry3d T_base_tcp_yaw = T_base_tcp_nominal * Eigen::AngleAxisd(yaw, Eigen::Vector3d::UnitZ());
    const Eigen::Isometry3d T_base_tool0 = T_base_tcp_yaw * T_tool0_tcp_.inverse();
    // RCLCPP_INFO(logger_, "%zu valid TCP orientations before filtering ", opw_kinematics::inverse(yaskawa_gp7, T_base_tool0).size());
    if (isValidYaw(T_base_tool0, scene))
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
    const planning_scene::PlanningSceneConstPtr &scene, const bool reverse)
{
  std::vector<geometry_msgs::msg::PoseStamped> result;
  if (poses.empty())
    return result;

  std::vector<Eigen::Isometry3d> T_nominal(poses.size());
  for (size_t i = 0; i < poses.size(); ++i)
    tf2::fromMsg(poses[i].pose, T_nominal[i]);

  // true if rotating pose i by `yaw` (about its own local Z) stays IK-reachable and collision-free
  auto isYawValidAt = [&](size_t i, double yaw) -> bool
  {
    const Eigen::Isometry3d T_pose_yaw = T_nominal[i] * Eigen::AngleAxisd(yaw, Eigen::Vector3d::UnitZ());
    const Eigen::Isometry3d T_base_tool0 = T_pose_yaw * T_tool0_tcp_.inverse();
    return isValidYaw(T_base_tool0, scene);
  };

  // overall direction of the window: first pose -> last pose, projected onto the plane
  // perpendicular to the tool's approach axis
  const Eigen::Vector3d z_axis = T_nominal.front().linear() * Eigen::Vector3d::UnitZ();
  Eigen::Vector3d first_to_last = T_nominal.back().translation() - T_nominal.front().translation();
  first_to_last -= first_to_last.dot(z_axis) * z_axis;
  const bool has_direction = first_to_last.norm() > 1e-6;   // false for a purely vertical window
  if (has_direction)
    first_to_last.normalize();
  if(reverse) 
    first_to_last = -first_to_last;

  constexpr double kAxisPreferenceWeight = 0.05;

  double best_yaw = 0.0;
  double best_score = -std::numeric_limits<double>::infinity();

  bool found = false;
  // iterate to find the best yaw towards the next point - Y axis towards the next point is preferred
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
    // 1 = Y points exactly along first->last, -1 = exactly backwards
    double alignment = 0.0;
    if (has_direction)
    {
      const Eigen::Vector3d y_axis =
          T_nominal.front().linear() * Eigen::AngleAxisd(yaw, Eigen::Vector3d::UnitZ()) * Eigen::Vector3d::UnitY();
      alignment = y_axis.dot(first_to_last);
    }else{
      RCLCPP_WARN(logger_, "solveCommonOrientation: no direction towards canal found");
    }

    // const double score = alignment + kAxisPreferenceWeight * std::cos(4.0 * yaw);
    const double score = alignment;

    if (score > best_score)
    {
      best_score = score;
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

void GlobalPlanner::visualizeSweep(const Eigen::Vector3d &p1, const Eigen::Vector3d &p2,
                                   const Eigen::Vector3d &n, const Eigen::Vector3d &side,
                                   const std::vector<Eigen::Vector3d> &collided,
                                   bool found, const Eigen::Vector3d &p2_out,
                                   double radius, double max_offset)
{
  using visualization_msgs::msg::Marker;
  visualization_msgs::msg::MarkerArray arr;
  const int base_id = 100 * sweep_vis_count_++;

  auto make = [&](int id, int type, float r, float g, float b, float a) {
    Marker m;
    m.header.frame_id = "base_link";
    m.header.stamp = rclcpp::Time(0);
    m.ns = "free_point_sweep";
    m.id = base_id + id;
    m.type = type;
    m.action = Marker::ADD;
    m.pose.orientation.w = 1.0;
    m.color.r = r; m.color.g = g; m.color.b = b; m.color.a = a;
    return m;
  };
  auto pt = [](const Eigen::Vector3d &v) {
    geometry_msgs::msg::Point p; p.x = v.x(); p.y = v.y(); p.z = v.z(); return p;
  };
  // cylinder marker from a to b (Marker::CYLINDER is centred, axis = local Z)
  auto cylinder = [&](int id, const Eigen::Vector3d &a, const Eigen::Vector3d &b,
                      float r, float g, float bl) {
    Marker m = make(id, Marker::CYLINDER, r, g, bl, 0.35f);
    const Eigen::Vector3d d = b - a;
    const Eigen::Quaterniond q = Eigen::Quaterniond::FromTwoVectors(Eigen::Vector3d::UnitZ(), d.normalized());
    m.pose.position = pt(0.5 * (a + b));
    m.pose.orientation = tf2::toMsg(q);
    m.scale.x = m.scale.y = 2.0 * radius;
    m.scale.z = d.norm();
    return m;
  };

  // plane: thin box at p2, thin side along n, wide along side, tall along Z
  {
    Marker m = make(0, Marker::CUBE, 0.2f, 0.4f, 1.0f, 0.25f);
    Eigen::Matrix3d R;
    R.col(0) = n; R.col(1) = side; R.col(2) = Eigen::Vector3d::UnitZ();
    m.pose.position = pt(p2);
    m.pose.orientation = tf2::toMsg(Eigen::Quaterniond(R));
    m.scale.x = 0.0005;
    m.scale.y = 2.0 * max_offset + 0.004;
    m.scale.z = 0.02;
    arr.markers.push_back(m);
  }
  // sweep line
  {
    Marker m = make(1, Marker::LINE_STRIP, 1.0f, 0.9f, 0.0f, 1.0f);
    m.scale.x = 0.0005;                                   // line width
    m.points = {pt(p2 - max_offset * side), pt(p2 + max_offset * side)};
    arr.markers.push_back(m);
  }
  // collided candidates
  if (!collided.empty())
  {
    Marker m = make(2, Marker::SPHERE_LIST, 1.0f, 0.1f, 0.1f, 1.0f);
    m.scale.x = m.scale.y = m.scale.z = 0.001;
    for (const auto &c : collided) m.points.push_back(pt(c));
    arr.markers.push_back(m);
  }
  // p1 (white), p2 (blue)
  {
    Marker m = make(3, Marker::SPHERE_LIST, 1.0f, 1.0f, 1.0f, 1.0f);
    m.scale.x = m.scale.y = m.scale.z = 0.003;
    m.points = {pt(p1)};
    arr.markers.push_back(m);
    Marker m2 = make(4, Marker::SPHERE_LIST, 0.2f, 0.4f, 1.0f, 1.0f);
    m2.scale = m.scale;
    m2.points = {pt(p2)};
    arr.markers.push_back(m2);
  }
  // original segment (red) and, if found, the free one (green)
  arr.markers.push_back(cylinder(5, p1, p2, 1.0f, 0.1f, 0.1f));
  if (found)
  {
    arr.markers.push_back(cylinder(6, p1, p2_out, 0.1f, 1.0f, 0.1f));
    Marker m = make(7, Marker::SPHERE_LIST, 0.1f, 1.0f, 0.1f, 1.0f);
    m.scale.x = m.scale.y = m.scale.z = 0.002;
    m.points = {pt(p2_out)};
    arr.markers.push_back(m);
  }

  sweep_pub_->publish(arr);
}

// Returns false if every angle in [-max_deg, +max_deg] collides.
// Candidates lie on the plane through p2 with normal (p2 - p1):
// p2 is shifted sideways only, never along the route.
bool GlobalPlanner::findFreeSecondPoint(const Eigen::Vector3d &p1, const Eigen::Vector3d &p2,
                                        double radius,
                                        Eigen::Vector3d &p2_out,
                                        double max_offset, double step)   // metres, e.g. 0.010 / 0.0005
{
  planning_scene::PlanningScenePtr scene;
  {
    planning_scene_monitor::LockedPlanningSceneRO locked(psm_);
    scene = planning_scene::PlanningScene::clone(locked);
  }
  // plane through p2, vertical, normal faces p1 horizontally (no z component)
  Eigen::Vector3d n = p1 - p2;
  n.z() = 0.0;
  if (n.norm() < 1e-6)                       // p1 directly above/below p2: no horizontal direction
  {
    if (segmentCollides(p1, p2, radius, scene)) return false;
    p2_out = p2;
    return true;
  }
  n.normalize();

  const Eigen::Vector3d side = Eigen::Vector3d::UnitZ().cross(n);

  std::vector<Eigen::Vector3d> collided;                       // for RViz
  for (double s = 0.0; s <= max_offset + 1e-9; s += step)
  {
    for (double sign : {+1.0, -1.0})
    {
      if (s == 0.0 && sign < 0) continue;
      const Eigen::Vector3d cand = p2 + sign * s * side;
      if (!segmentCollides(p1, cand, radius, scene))
      {
        p2_out = cand;
        visualizeSweep(p1, p2, n, side, collided, true, p2_out, radius, max_offset);
        return true;
      }
      collided.push_back(cand);
    }
  }
  visualizeSweep(p1, p2, n, side, collided, false, p2, radius, max_offset);
  return false;
}

void GlobalPlanner::visualizeSweepAvg(const Eigen::Vector3d &p1, const Eigen::Vector3d &p2,
                                   const Eigen::Vector3d &n, const Eigen::Vector3d &side,
                                   const std::vector<Eigen::Vector3d> &collided,
                                   bool found,
                                   const Eigen::Vector3d &cand_first, const Eigen::Vector3d &cand_sec,
                                   const Eigen::Vector3d &p2_out,
                                   double radius, double max_offset)
{
  using visualization_msgs::msg::Marker;
  visualization_msgs::msg::MarkerArray arr;
  const int base_id = 100 * sweep_vis_count_++;

  auto make = [&](int id, int type, float r, float g, float b, float a) {
    Marker m;
    m.header.frame_id = "base_link";
    m.header.stamp = rclcpp::Time(0);
    m.ns = "free_point_sweep_avg";
    m.id = base_id + id;
    m.type = type;
    m.action = Marker::ADD;
    m.pose.orientation.w = 1.0;
    m.color.r = r; m.color.g = g; m.color.b = b; m.color.a = a;
    return m;
  };
  auto pt = [](const Eigen::Vector3d &v) {
    geometry_msgs::msg::Point p; p.x = v.x(); p.y = v.y(); p.z = v.z(); return p;
  };
  // cylinder marker from a to b (Marker::CYLINDER is centred, axis = local Z)
  auto cylinder = [&](int id, const Eigen::Vector3d &a, const Eigen::Vector3d &b,
                      float r, float g, float bl) {
    Marker m = make(id, Marker::CYLINDER, r, g, bl, 0.35f);
    const Eigen::Vector3d d = b - a;
    const Eigen::Quaterniond q = Eigen::Quaterniond::FromTwoVectors(Eigen::Vector3d::UnitZ(), d.normalized());
    m.pose.position = pt(0.5 * (a + b));
    m.pose.orientation = tf2::toMsg(q);
    m.scale.x = m.scale.y = 2.0 * radius;
    m.scale.z = d.norm();
    return m;
  };
  auto sphere = [&](int id, const Eigen::Vector3d &v, float r, float g, float bl, double size) {
    Marker m = make(id, Marker::SPHERE_LIST, r, g, bl, 1.0f);
    m.scale.x = m.scale.y = m.scale.z = size;
    m.points = {pt(v)};
    return m;
  };

  // plane: thin box at p2, thin side along n, wide along side, tall along Z
  {
    Marker m = make(0, Marker::CUBE, 0.2f, 0.4f, 1.0f, 0.25f);
    Eigen::Matrix3d R;
    R.col(0) = n; R.col(1) = side; R.col(2) = Eigen::Vector3d::UnitZ();
    m.pose.position = pt(p2);
    m.pose.orientation = tf2::toMsg(Eigen::Quaterniond(R));
    m.scale.x = 0.0005;
    m.scale.y = 2.0 * max_offset + 0.004;
    m.scale.z = 0.02;
    arr.markers.push_back(m);
  }
  // sweep line
  {
    Marker m = make(1, Marker::LINE_STRIP, 1.0f, 0.9f, 0.0f, 1.0f);
    m.scale.x = 0.0005;                                   // line width
    m.points = {pt(p2 - max_offset * side), pt(p2 + max_offset * side)};
    arr.markers.push_back(m);
  }
  // collided candidates
  if (!collided.empty())
  {
    Marker m = make(2, Marker::SPHERE_LIST, 1.0f, 0.1f, 0.1f, 1.0f);
    m.scale.x = m.scale.y = m.scale.z = 0.001;
    for (const auto &c : collided) m.points.push_back(pt(c));
    arr.markers.push_back(m);
  }
  // p1 (white), p2 (blue)
  arr.markers.push_back(sphere(3, p1, 1.0f, 1.0f, 1.0f, 0.003));
  arr.markers.push_back(sphere(4, p2, 0.2f, 0.4f, 1.0f, 0.003));
  // original segment (red)
  arr.markers.push_back(cylinder(5, p1, p2, 1.0f, 0.1f, 0.1f));

  if (found)
  {
    // first free candidate found while sweeping outward (orange)
    arr.markers.push_back(cylinder(6, p1, cand_first, 1.0f, 0.6f, 0.0f));
    arr.markers.push_back(sphere(7, cand_first, 1.0f, 0.6f, 0.0f, 0.0025));
    // last free candidate before the sweep collided further out (cyan)
    arr.markers.push_back(cylinder(8, p1, cand_sec, 0.0f, 0.9f, 0.9f));
    arr.markers.push_back(sphere(9, cand_sec, 0.0f, 0.9f, 0.9f, 0.0025));
    // result: midpoint of the two (green)
    arr.markers.push_back(cylinder(10, p1, p2_out, 0.1f, 1.0f, 0.1f));
    arr.markers.push_back(sphere(11, p2_out, 0.1f, 1.0f, 0.1f, 0.003));
  }

  sweep_pub_->publish(arr);
}

bool GlobalPlanner::findFreeSecondPointAvg(const Eigen::Vector3d &p1, const Eigen::Vector3d &p2,
                                        double radius,
                                        Eigen::Vector3d &p2_out,
                                        double max_offset, double step)   // metres, e.g. 0.010 / 0.0005
{
  planning_scene::PlanningScenePtr scene;
  {
    planning_scene_monitor::LockedPlanningSceneRO locked(psm_);
    scene = planning_scene::PlanningScene::clone(locked);
  }
  // plane through p2, vertical, normal faces p1 horizontally (no z component)
  Eigen::Vector3d n = p1 - p2;
  n.z() = 0.0;
  if (n.norm() < 1e-6)                       // p1 directly above/below p2: no horizontal direction
  {
    if (segmentCollides(p1, p2, radius, scene)) return false;
    p2_out = p2;
    return true;
  }
  n.normalize();
  const Eigen::Vector3d side = Eigen::Vector3d::UnitZ().cross(n);
  std::vector<Eigen::Vector3d> collided;                       // for RViz

  double dir = 0.0;
  double start_s = 0.0;
  Eigen::Vector3d cand_first;
  bool found_first = false;

  for (double s = 0.0; !found_first && s <= max_offset + 1e-9; s += step)
  {
    for (double sign : {+1.0, -1.0})
    {
      if (s == 0.0 && sign < 0) continue;
      const Eigen::Vector3d cand = p2 + sign * s * side;
      if (!segmentCollides(p1, cand, radius, scene))
      {
        dir = sign;
        start_s = s;
        cand_first = cand;
        found_first = true;
        break;
      }
      collided.push_back(cand);
    }
  }

  if (!found_first)
  {
    visualizeSweepAvg(p1, p2, n, side, collided, false, p2, p2, p2, radius, max_offset);
    return false;
  }

  // sweep further in the same direction, keeping the latest free candidate before it collides
  Eigen::Vector3d cand_sec = cand_first;
  for (double s = start_s + step; s <= max_offset + 1e-9; s += step)
  {
    const Eigen::Vector3d cand = p2 + dir * s * side;
    if (segmentCollides(p1, cand, radius, scene))
      break;
    cand_sec = cand;
  }

  p2_out = 0.5 * (cand_first + cand_sec);
  visualizeSweepAvg(p1, p2, n, side, collided, true, cand_first, cand_sec, p2_out, radius, max_offset);
  return true;
}

bool GlobalPlanner::segmentCollides(const Eigen::Vector3d &p1_base, const Eigen::Vector3d &p2_base,
                                    double radius,
                                    const planning_scene::PlanningSceneConstPtr &scene,
                                    double end_margin)
{

  // world objects live in the planning frame ("world"), so move the points there
  const Eigen::Isometry3d &T_world_base = scene->getFrameTransform("base_link");
  const Eigen::Vector3d p1 = T_world_base * p1_base;
  const Eigen::Vector3d p2 = T_world_base * p2_base;

  Eigen::Vector3d d = p2 - p1;
  const double len = d.norm() - 2.0 * end_margin;
  if (len <= 1e-6) return false;
  d.normalize();

  // fcl::Cylinder is centred at its origin, axis = local Z
  Eigen::Isometry3d T_cyl = Eigen::Isometry3d::Identity();
  T_cyl.translation() = 0.5 * (p1 + p2);
  T_cyl.linear() = Eigen::Quaterniond::FromTwoVectors(Eigen::Vector3d::UnitZ(), d).toRotationMatrix();

  auto cyl_geom = std::make_shared<fcl::Cylinderd>(radius, len);
  fcl::CollisionObjectd cyl(cyl_geom, collision_detection::transform2fcl(T_cyl));

  fcl::CollisionRequestd req;          // defaults: stop at first contact
  for (const auto &[id, obj] : *scene->getWorld())
  {
    for (size_t k = 0; k < obj->shapes_.size(); ++k)
    {
      auto g = collision_detection::createCollisionGeometry(obj->shapes_[k], obj.get());
      if (!g) continue;                 // unsupported shape type
      fcl::CollisionObjectd other(g->collision_geometry_,
                                  collision_detection::transform2fcl(obj->global_shape_poses_[k]));
      fcl::CollisionResultd res;
      if (fcl::collide(&cyl, &other, req, res) > 0)
      {
        RCLCPP_DEBUG(logger_, "segment hits '%s'", id.c_str());
        return true;
      }
    }
  }
  return false;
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
  constexpr size_t kEdgeCountFront = 3;
  constexpr size_t kEdgeCountBack = 3;
  
  // For short path
  const bool use_outward_middle = n > kEdgeCountFront + kEdgeCountBack;

  if (!use_outward_middle)
  {
    std::vector<geometry_msgs::msg::PoseStamped> common = solveCommonOrientation(ps_base_link, scene, false);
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
    std::vector<geometry_msgs::msg::PoseStamped> common = solveCommonOrientation(front, scene, false);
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
    std::vector<geometry_msgs::msg::PoseStamped> common = solveCommonOrientation(back, scene, true);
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
