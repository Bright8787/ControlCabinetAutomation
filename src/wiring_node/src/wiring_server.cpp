#include "wiring_node/wiring_server.hpp"
#include "wiring_node/job_exporter.hpp"
#include <Eigen/Geometry>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <moveit_msgs/msg/collision_object.hpp>
#include <moveit_msgs/msg/planning_scene.hpp>
#include <moveit/planning_scene_monitor/planning_scene_monitor.h>
#include <moveit_msgs/msg/robot_trajectory.hpp>
#include <moveit_task_constructor_msgs/msg/solution.hpp>
#include <trajectory_msgs/msg/joint_trajectory.hpp>
#include <shape_msgs/msg/mesh.hpp>
#include <geometric_shapes/shapes.h>
#include <geometric_shapes/mesh_operations.h>
#include <geometric_shapes/shape_operations.h>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <tf2_ros/static_transform_broadcaster.h>
#include <tf2_ros/buffer.h>
#include <tf2_eigen/tf2_eigen.hpp> 
#include <tf2_ros/transform_listener.h>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
#include <moveit_visual_tools/moveit_visual_tools.h>
#include <chrono>
#include <thread>
#include <functional>
#include <tf2_eigen/tf2_eigen.hpp>   
#include <moveit/task_constructor/container.h>
#include <moveit/task_constructor/stages/generate_pose.h>
#include <moveit/task_constructor/stages/compute_ik.h>
#include <utility>
                           // current joint states

WiringServer::WiringServer(const rclcpp::NodeOptions &options)
    : Node("wiring_server", options)
{
  wire_insertion_service_ = this->create_service<wiring_node::srv::WireInsert>(
      "wire_insertion",
      std::bind(&WiringServer::wireInsertionService, this,
                std::placeholders::_1, std::placeholders::_2));

  wire_routing_service_ = this->create_service<wiring_node::srv::PlanPath>(
      "wire_routing",
      std::bind(&WiringServer::wireRoutingService, this,
                std::placeholders::_1, std::placeholders::_2));

  display_traj_pub_ = this->create_publisher<moveit_msgs::msg::DisplayTrajectory>(
      "/display_planned_path", 1);
  // Already declared when set via launch (automatically_declare_parameters_from_overrides)
  if (!this->has_parameter("stage_nr"))
  {
    this->declare_parameter<int>("stage_nr", 5);
  }
  stage_nr = this->get_parameter("stage_nr").as_int();

  RCLCPP_INFO(this->get_logger(), "WiringServer ready.");
}

geometry_msgs::msg::TransformStamped WiringServer::transformFrameXToFrameY(const std::string &object_frame_ref, const std::string &object_frame)
{

  geometry_msgs::msg::TransformStamped transformWorkSpaceFrame_;
  try
  {
     transformWorkSpaceFrame_ = tf_buffer_->lookupTransform(object_frame_ref, object_frame, tf2::TimePointZero);
  }
  catch (const tf2::TransformException &ex)
  {
    RCLCPP_WARN(this->get_logger(), "Transform failed: %s", ex.what());
  }
  return transformWorkSpaceFrame_;
}

std::vector<geometry_msgs::msg::PoseStamped> WiringServer::insertIntermediatePoints(
    const geometry_msgs::msg::PoseStamped &a, const geometry_msgs::msg::PoseStamped &b, int n)
{
  std::vector<geometry_msgs::msg::PoseStamped> result;
  if (n <= 0)
    return result;

  // recursively bisect, splitting the two halves symmetrically: for an odd
  // count, the exact midpoint is included and the halves get equal leftover
  // counts; for an even count, there's no single center point to include - the
  // two halves each get count/2 and are recursed into directly. This is what
  // makes n=2 land at 1/4 and 3/4 (not 1/4 and 1/2) - produces exactly n points,
  // symmetric and in order from a to b.
  std::function<void(const geometry_msgs::msg::PoseStamped &, const geometry_msgs::msg::PoseStamped &, int)> bisect =
      [&](const geometry_msgs::msg::PoseStamped &p1, const geometry_msgs::msg::PoseStamped &p2, int remaining)
  {
    if (remaining <= 0)
      return;

    geometry_msgs::msg::PoseStamped mid = p1;
    mid.pose.position.x = (p1.pose.position.x + p2.pose.position.x) / 2.0;
    mid.pose.position.y = (p1.pose.position.y + p2.pose.position.y) / 2.0;
    mid.pose.position.z = (p1.pose.position.z + p2.pose.position.z) / 2.0;

    Eigen::Quaterniond q1, q2;
    tf2::fromMsg(p1.pose.orientation, q1);
    tf2::fromMsg(p2.pose.orientation, q2);
    mid.pose.orientation = tf2::toMsg(q1.slerp(0.5, q2));

    if (remaining % 2 == 1)
    {
      const int half = remaining / 2;
      bisect(p1, mid, half);
      result.push_back(mid);
      bisect(mid, p2, half);
    }
    else
    {
      const int half = remaining / 2;
      bisect(p1, mid, half);
      bisect(mid, p2, half);
    }
  };

  bisect(a, b, n);
  return result;
}

void WiringServer::findTCPPoseFromFlange(){

    geometry_msgs::msg::TransformStamped transformStamped_ = transformFrameXToFrameY("tool0","tcp");
    tf2::Quaternion q(transformStamped_.transform.rotation.x, transformStamped_.transform.rotation.y,
                      transformStamped_.transform.rotation.z, transformStamped_.transform.rotation.w);

    double Rx, Ry, Rz;                       
    tf2::Matrix3x3(q).getRPY(Rx, Ry, Rz);
    RCLCPP_INFO(this->get_logger(), "TCP to Flange Position: x: %f y: %f z: %f\nOrientation: Rx: %f Ry: %f Rz: %f\n", 
                                              transformStamped_.transform.translation.x, transformStamped_.transform.translation.y, transformStamped_.transform.translation.z, Rx, Ry, Rz );

    transformStamped_ = transformFrameXToFrameY("base_link","reference_frame");
    tf2::Quaternion q_world(transformStamped_.transform.rotation.x, transformStamped_.transform.rotation.y,
                      transformStamped_.transform.rotation.z, transformStamped_.transform.rotation.w);

    tf2::Matrix3x3(q_world).getRPY(Rx, Ry, Rz);
    RCLCPP_INFO(this->get_logger(), "reference_frame to PLC World Position: x: %f y: %f z: %f\nOrientation: Rx: %f Ry: %f Rz: %f\n", 
                                              transformStamped_.transform.translation.x, transformStamped_.transform.translation.y, transformStamped_.transform.translation.z, Rx, Ry, Rz );                                
}


geometry_msgs::msg::TransformStamped WiringServer::transformFrameToBaseLink(const std::string &object_frame)
{

  geometry_msgs::msg::TransformStamped transformWorkSpaceFrame_;
  try
  {
     transformWorkSpaceFrame_ = tf_buffer_->lookupTransform("base_link", object_frame , tf2::TimePointZero);
  }
  catch (const tf2::TransformException &ex)
  {
    RCLCPP_WARN(this->get_logger(), "Transform failed: %s", ex.what());
  }
  return transformWorkSpaceFrame_;
}
void WiringServer::init()
{

  move_group_interface = std::make_shared<moveit::planning_interface::MoveGroupInterface>(
    shared_from_this(), "gp7_arm");

  global_planner_ = std::make_unique<GlobalPlannerSpace::GlobalPlanner>(shared_from_this(), move_group_interface->getRobotModel(), tcp, arm_group_name);

  tf_buffer_ = std::make_shared<tf2_ros::Buffer>(this->get_clock());
  tf_listener_ = std::make_shared<tf2_ros::TransformListener>(*tf_buffer_);

  namespace mtc = moveit::task_constructor;
  pipeline_planner = std::make_shared<mtc::solvers::PipelinePlanner>(shared_from_this(), "ompl");
  pipeline_planner->setPlannerId("RRTConnectkConfigDefault");
  pipeline_planner->setMaxVelocityScalingFactor(0.3);
  pipeline_planner->setMaxAccelerationScalingFactor(0.3);
  pipeline_planner->setTimeout(5.0);   

  cartesian_planner = std::make_shared<mtc::solvers::CartesianPath>();
  cartesian_planner->setMaxVelocityScalingFactor(0.05);
  cartesian_planner->setMaxAccelerationScalingFactor(0.05);
  cartesian_planner->setStepSize(0.001);
  cartesian_planner->setMinFraction(0.98);
  cartesian_planner->setTimeout(5.0);   

  base_link_frame_id = move_group_interface->getPlanningFrame();
  move_group_interface->setPlanningTime(5.0);

  frame_id = "world";

  visual_tools_solution_ = std::make_shared<moveit_visual_tools::MoveItVisualTools>(
      shared_from_this(), "reference_frame", "/wiring_solution",
      move_group_interface->getRobotModel());
  visual_tools_solution_->loadRemoteControl();
  visual_tools_solution_->deleteAllMarkers();
  visual_tools_solution_->trigger();

  visual_tools_path_ = std::make_shared<moveit_visual_tools::MoveItVisualTools>(
      shared_from_this(), base_link_frame_id, "/wiring_path",
      move_group_interface->getRobotModel());
  visual_tools_path_->loadRemoteControl();
  visual_tools_path_->deleteAllMarkers();
  visual_tools_path_->trigger();

  auto workspace_pose_msg = geometry_msgs::msg::PoseStamped();
  workspace_pose_msg.header.frame_id = "world";
  workspace_pose_msg.pose.position.x = 0.0;
  workspace_pose_msg.pose.position.y = 0.0;
  workspace_pose_msg.pose.position.z = 0.0;

  auto adapter_pose_msg = geometry_msgs::msg::PoseStamped();
  adapter_pose_msg.header.frame_id = "world";
  adapter_pose_msg.pose.position.x = -1.15;
  adapter_pose_msg.pose.position.y = 0.0;
  adapter_pose_msg.pose.position.z = 0.3;

  // Test Pose
  // auto cabinet_pose_msg = geometry_msgs::msg::PoseStamped();
  // cabinet_pose_msg.header.frame_id = "world";
  // cabinet_pose_msg.pose.position.x = -0.835;
  // cabinet_pose_msg.pose.position.y = -0.23;
  // cabinet_pose_msg.pose.position.z = 0.610;
  // cabinet_pose_msg.pose.orientation.x = 0.0;
  // cabinet_pose_msg.pose.orientation.y = 0.0;
  // cabinet_pose_msg.pose.orientation.z = -0.707108;
  // cabinet_pose_msg.pose.orientation.w = 0.707105;

  auto ceiling_pose_msg = geometry_msgs::msg::PoseStamped();
  ceiling_pose_msg.header.frame_id = "world";
  ceiling_pose_msg.pose.position.x = 0.0;
  ceiling_pose_msg.pose.position.y = 0.0;
  ceiling_pose_msg.pose.position.z = 1.3;


  auto vorrichtung_pose_msg = geometry_msgs::msg::PoseStamped();
  vorrichtung_pose_msg.header.frame_id = "world";
  vorrichtung_pose_msg.pose.position.x = -0.835;
  vorrichtung_pose_msg.pose.position.y = -0.600;
  vorrichtung_pose_msg.pose.position.z = 0.610;

  // Ohne Schaltschrank
  auto cabinet_pose_msg = geometry_msgs::msg::PoseStamped();
  cabinet_pose_msg.header.frame_id = "world";
  cabinet_pose_msg.pose.position.x = -0.340;
  cabinet_pose_msg.pose.position.y = -0.605;
  cabinet_pose_msg.pose.position.z = 0.6212; // 0.6152
  cabinet_pose_msg.pose.orientation.x = 0.0;
  cabinet_pose_msg.pose.orientation.y = 0.0;
  cabinet_pose_msg.pose.orientation.z = 0.707108;
  cabinet_pose_msg.pose.orientation.w = 0.707105;

  const std::string gp7_adapter_mesh_path =
      "file:///root/ros2_ws/ControlCabinetAutomation/install/assembly_schaltschrank_description"
      "/share/assembly_schaltschrank_description/meshes/adapterGP7.stl";
  const std::string workspace_mesh_path =
      "file:///root/ros2_ws/ControlCabinetAutomation/install/assembly_schaltschrank_description"
      "/share/assembly_schaltschrank_description/meshes/anlage.stl";
  const std::string cabinet_mesh_path =
      "file:///root/ros2_ws/ControlCabinetAutomation/install/assembly_schaltschrank_description"
      "/share/assembly_schaltschrank_description/meshes/Schaltschrank_Demo_Versuch_3_stl.stl";
  const std::string rueckwand_mesh_path =
      "file:///root/ros2_ws/ControlCabinetAutomation/install/assembly_schaltschrank_description"
      "/share/assembly_schaltschrank_description/meshes/Schatlschrank_Demo_Versuch_4_Rückwand.stl";
  const std::string vorrichtung_mesh_path =
      "file:///root/ros2_ws/ControlCabinetAutomation/install/assembly_schaltschrank_description"
      "/share/assembly_schaltschrank_description/meshes/Vorrichtung_Leer.stl";

  addObjectToScene(workspace_pose_msg, "workspace", workspace_mesh_path);
  addObjectToScene(adapter_pose_msg, "adapter", gp7_adapter_mesh_path);
  // addObjectToScene(cabinet_pose_msg, "cabinet", cabinet_mesh_path);
  addObjectToScene(vorrichtung_pose_msg, "vorrichtung", vorrichtung_mesh_path);
  addObjectToScene(cabinet_pose_msg, "cabinet", rueckwand_mesh_path);
  addCeilingToScene(ceiling_pose_msg,"ceiling");

  transformCabinetFrame = transformFrameXToFrameY("base_link","cabinet_frame");
  
  // create reference frame
  if (!tf_broadcaster_)
  {
    tf_broadcaster_ = std::make_shared<tf2_ros::StaticTransformBroadcaster>(this);
  }
  // Reference Frame
  geometry_msgs::msg::TransformStamped tf_msg;
  tf_msg.header.stamp = this->now();
  tf_msg.header.frame_id = "vorrichtung_frame";
  tf_msg.child_frame_id = "reference_frame";
  tf_msg.transform.translation.x = 0.030; // Acutally Wrong Value
  tf_msg.transform.translation.y = 0.030;
  tf_msg.transform.translation.z = 0.010;
  tf_msg.transform.rotation.w = 1.0; 
  tf_broadcaster_->sendTransform(tf_msg);

  // Start Frame
  tf_msg.header.stamp = this->now();
  tf_msg.header.frame_id = "reference_frame";
  tf_msg.child_frame_id = "start_frame";
  tf_msg.transform.translation.x = 0;
  tf_msg.transform.translation.y = 0;
  tf_msg.transform.translation.z = 0.2;
  tf_msg.transform.rotation.w = 1.0; 
  tf_broadcaster_->sendTransform(tf_msg);

  findTCPPoseFromFlange();

  RCLCPP_INFO(this->get_logger(), "MoveGroupInterface and planners initialised");
}

void WiringServer::addCeilingToScene(const geometry_msgs::msg::PoseStamped & target_pose, const std::string &object_id){
  
  moveit::planning_interface::PlanningSceneInterface planning_scene_interface;
  geometry_msgs::msg::Pose pose;
  pose.position.x = target_pose.pose.position.x;
  pose.position.y = target_pose.pose.position.y;
  pose.position.z = target_pose.pose.position.z;
  pose.orientation.x = target_pose.pose.orientation.x;
  pose.orientation.y = target_pose.pose.orientation.y;
  pose.orientation.z = target_pose.pose.orientation.z;
  pose.orientation.w = target_pose.pose.orientation.w;

  moveit_msgs::msg::CollisionObject collision_object;
  collision_object.header.frame_id = target_pose.header.frame_id;
  collision_object.id = "ceiling";
  shape_msgs::msg::SolidPrimitive primitive;
  // Define the size of the box in meters
  primitive.type = primitive.BOX;
  primitive.dimensions.resize(3);
  primitive.dimensions[primitive.BOX_X] = 5.0;
  primitive.dimensions[primitive.BOX_Y] = 2.0;
  primitive.dimensions[primitive.BOX_Z] = 0.01;
  
  collision_object.primitives.push_back(primitive);
  collision_object.primitive_poses.push_back(pose);
  collision_object.operation = collision_object.ADD;

  planning_scene_interface.applyCollisionObjects({collision_object});

  if (!tf_broadcaster_)
  {
    tf_broadcaster_ = std::make_shared<tf2_ros::StaticTransformBroadcaster>(this);
  }

  geometry_msgs::msg::TransformStamped tf_msg;
  tf_msg.header.stamp = this->now();
  tf_msg.header.frame_id = target_pose.header.frame_id;
  tf_msg.child_frame_id = object_id + "_frame";
  tf_msg.transform.translation.x = pose.position.x;
  tf_msg.transform.translation.y = pose.position.y;
  tf_msg.transform.translation.z = pose.position.z;
  tf_msg.transform.rotation.x = pose.orientation.x;
  tf_msg.transform.rotation.y = pose.orientation.y;
  tf_msg.transform.rotation.z = pose.orientation.z;
  tf_msg.transform.rotation.w = pose.orientation.w;
  tf_broadcaster_->sendTransform(tf_msg);
  RCLCPP_INFO(this->get_logger(), "%s added to planning scene", object_id.c_str());

}
void WiringServer::addObjectToScene(const geometry_msgs::msg::PoseStamped & target_pose, const std::string &object_id, const std::string &object_path){
  
  moveit::planning_interface::PlanningSceneInterface planning_scene_interface;
  moveit_msgs::msg::CollisionObject object;
  object.id = object_id;
  object.header.frame_id = target_pose.header.frame_id;
  
  geometry_msgs::msg::Pose pose;
  pose.position.x = target_pose.pose.position.x;
  pose.position.y = target_pose.pose.position.y;
  pose.position.z = target_pose.pose.position.z;
  pose.orientation.x = target_pose.pose.orientation.x;
  pose.orientation.y = target_pose.pose.orientation.y;
  pose.orientation.z = target_pose.pose.orientation.z;
  pose.orientation.w = target_pose.pose.orientation.w;

  shapes::Mesh *mesh = shapes::createMeshFromResource(
      object_path,
      Eigen::Vector3d(0.001, 0.001, 0.001) // mm → m
  );

  if (!mesh)
  {
    RCLCPP_ERROR(this->get_logger(), "Failed to load object mesh from: %s", object_path.c_str());
    return;
  }

  shape_msgs::msg::Mesh object_mesh_msg;
  shapes::ShapeMsg object_shape_msg;
  shapes::constructMsgFromShape(mesh, object_shape_msg);
  object_mesh_msg = boost::get<shape_msgs::msg::Mesh>(object_shape_msg);
  delete mesh;

  object.meshes.push_back(object_mesh_msg);
  object.mesh_poses.push_back(pose);
  object.operation = moveit_msgs::msg::CollisionObject::ADD;

  moveit_msgs::msg::ObjectColor object_color;
  object_color.id = object.id;
  object_color.color.r = 0.9f;
  object_color.color.g = 0.9f;
  object_color.color.b = 0.9f;
  object_color.color.a = 1.0f;

  planning_scene_interface.applyCollisionObjects({object}, {object_color});

  if (!tf_broadcaster_)
  {
    tf_broadcaster_ = std::make_shared<tf2_ros::StaticTransformBroadcaster>(this);
  }

  geometry_msgs::msg::TransformStamped tf_msg;
  tf_msg.header.stamp = this->now();
  tf_msg.header.frame_id = target_pose.header.frame_id;
  tf_msg.child_frame_id = object_id + "_frame";
  tf_msg.transform.translation.x = pose.position.x;
  tf_msg.transform.translation.y = pose.position.y;
  tf_msg.transform.translation.z = pose.position.z;
  tf_msg.transform.rotation.x = pose.orientation.x;
  tf_msg.transform.rotation.y = pose.orientation.y;
  tf_msg.transform.rotation.z = pose.orientation.z;
  tf_msg.transform.rotation.w = pose.orientation.w;
  tf_broadcaster_->sendTransform(tf_msg);
  RCLCPP_INFO(this->get_logger(), "%s added to planning scene", object_id.c_str());

}

std::vector<wiring_node::msg::StagePoses> WiringServer::convertJointTrajToPoseTraj(
    const moveit_task_constructor_msgs::msg::Solution &solution, const std::string &target_frame)
{
  std::vector<wiring_node::msg::StagePoses> cartesian_poses;

  const moveit::core::RobotModelConstPtr robot_model = move_group_interface->getRobotModel();
  if (!robot_model->hasLinkModel(tcp))
  {
    RCLCPP_ERROR(this->get_logger(),
                 "Robot model has no link '%s' — cannot compute forward kinematics", tcp.c_str());
    return cartesian_poses;
  }

  Eigen::Isometry3d to_target = Eigen::Isometry3d::Identity(); // Get Transformation Matrix to the according frame
  if (target_frame != robot_model->getModelFrame()) {
    try {
      geometry_msgs::msg::TransformStamped tf_stamped =
          tf_buffer_->lookupTransform(target_frame, robot_model->getModelFrame(), tf2::TimePointZero);
      to_target = tf2::transformToEigen(tf_stamped);
    } catch (const tf2::TransformException &ex) {
      RCLCPP_ERROR(this->get_logger(), "Cannot transform to '%s': %s", target_frame.c_str(), ex.what());
      return cartesian_poses;
    }
  }


  moveit::core::RobotState state(robot_model);
  state.setToDefaultValues();


  for (const auto &sub : solution.sub_trajectory)
  {
    const trajectory_msgs::msg::JointTrajectory &joint_trajectory = sub.trajectory.joint_trajectory;
    if (joint_trajectory.joint_names.empty()){
      continue;
    }
      
      wiring_node::msg::StagePoses stage_poses;
      stage_poses.stage_id = sub.info.stage_id;         

    for (const trajectory_msgs::msg::JointTrajectoryPoint &waypoint : joint_trajectory.points)
    {
      state.setVariablePositions(joint_trajectory.joint_names, waypoint.positions);
      state.update();

      const Eigen::Isometry3d ee_in_target = to_target * state.getGlobalLinkTransform(tcp);
      const Eigen::Quaterniond q(ee_in_target.rotation());

      geometry_msgs::msg::Pose pose;
      pose.position.x = ee_in_target.translation().x();
      pose.position.y = ee_in_target.translation().y();
      pose.position.z = ee_in_target.translation().z();
      pose.orientation.x = q.x();
      pose.orientation.y = q.y();
      pose.orientation.z = q.z();
      pose.orientation.w = q.w();

      stage_poses.poses.push_back(pose);
    }
    cartesian_poses.push_back(std::move(stage_poses)); 
    
  }

  RCLCPP_INFO(this->get_logger(), "Converted MTC solution to %zu Stages", cartesian_poses.size());
  return cartesian_poses;
}

void WiringServer::visualizePath(const std::vector<geometry_msgs::msg::PoseStamped> &poses,
                                 const std::string &label)
{
  if (!visual_tools_path_ || poses.empty())
    return;

  // publishPath() needs plain Pose
  std::vector<geometry_msgs::msg::Pose> path;
  path.reserve(poses.size());
  for (const auto &ps : poses)
    path.push_back(ps.pose);
  visual_tools_path_->deleteAllMarkers();

  // Line through all waypoints (the route itself)
  if (path.size() >= 2)
    visual_tools_path_->publishPath(path, rviz_visual_tools::ORANGE, rviz_visual_tools::XSMALL);

  // Axis + index at every waypoint so orientation and order are visible
  for (size_t i = 0; i < path.size(); ++i)
  {
    visual_tools_path_->publishAxis(path[i], rviz_visual_tools::XXXSMALL);

    geometry_msgs::msg::Pose idx_pose = path[i];
    idx_pose.position.z += 0.005;
    visual_tools_path_->publishText(idx_pose, std::to_string(i), rviz_visual_tools::WHITE,
                                    rviz_visual_tools::SMALL, false);
  }

  // Start / end highlighted
  visual_tools_path_->publishSphere(path.front(), rviz_visual_tools::GREEN, rviz_visual_tools::SMALL);
  visual_tools_path_->publishSphere(path.back(), rviz_visual_tools::RED, rviz_visual_tools::SMALL);

  // Label
  geometry_msgs::msg::Pose text_pose = path.front();
  text_pose.position.z += 0.02;
  visual_tools_path_->publishText(text_pose, label, rviz_visual_tools::WHITE, rviz_visual_tools::XLARGE, false);

  visual_tools_path_->trigger();
  RCLCPP_INFO(this->get_logger(), "Published '%s' path to RViz (%zu waypoints)", label.c_str(), path.size());
}



void WiringServer::visualizeSolution( const std::vector<wiring_node::msg::StagePoses> &stage_poses ,const std::string &label)
{
  if (!visual_tools_solution_)
    return;
  size_t total_waypoint = 0; 
  auto joint_model_group_ptr  =
      move_group_interface->getRobotModel()->getJointModelGroup(arm_group_name);
  const moveit::core::LinkModel *tcp_link =
      move_group_interface->getRobotModel()->getLinkModel(tcp);


  // // Green poly-line tracing the TCP through every stage of the MTC solution.
  // for (const auto &sub : solution.sub_trajectory)
  // {
  //   if (sub.trajectory.joint_trajectory.points.empty())
  //     continue;
  //   visual_tools_solution_->publishTrajectoryLine(sub.trajectory, tcp_link, joint_model_group_ptr, rviz_visual_tools::LIME_GREEN);
  // }

  // Waypoints of each stage 
  for (const wiring_node::msg::StagePoses &stage : stage_poses){
    // Coordinate axes at every waypoint pose so the tool orientation is visible.
    for (const geometry_msgs::msg::Pose &pose : stage.poses)
      visual_tools_solution_->publishAxis(pose, rviz_visual_tools::XXXSMALL);

    total_waypoint += stage.poses.size();
  }

  if (!stage_poses.empty())
  {
    geometry_msgs::msg::Pose text_pose = stage_poses.front().poses.front();
    text_pose.position.z += 0.01;
    visual_tools_solution_->publishText(text_pose, label, rviz_visual_tools::WHITE, rviz_visual_tools::XLARGE,
                               /*static_id=*/false);
  }

 
  visual_tools_solution_->trigger();

  RCLCPP_INFO(this->get_logger(), "Published '%s' path to RViz (%zu waypoints)", label.c_str(),
              total_waypoint);
}

void WiringServer::visualizeConstraints(const moveit_msgs::msg::Constraints &c,
                                        const std::string &label, size_t id)
{
  if (!visual_tools_solution_)
    return;
  auto &vt = *visual_tools_solution_;
  visual_tools_solution_->deleteAllMarkers();
  // Position constraints -> wireframe box
  for (const auto &pc : c.position_constraints)
  {
    for (size_t k = 0; k < pc.constraint_region.primitives.size(); ++k)
    {
      const auto &prim = pc.constraint_region.primitives[k];
      if (prim.type != shape_msgs::msg::SolidPrimitive::BOX)
        continue;
      Eigen::Isometry3d box_pose;
      tf2::fromMsg(pc.constraint_region.primitive_poses[k], box_pose);
      vt.publishWireframeCuboid(box_pose,
                                prim.dimensions[0], prim.dimensions[1], prim.dimensions[2],
                                rviz_visual_tools::YELLOW, "pos_constraint", id * 10 + k);

      geometry_msgs::msg::Pose text_pose = pc.constraint_region.primitive_poses[k];
      text_pose.position.z += 0.5 * prim.dimensions[2] + 0.01;
      vt.publishText(text_pose, label, rviz_visual_tools::YELLOW, rviz_visual_tools::SMALL, false);
    }
  }

  // Orientation constraints -> nominal axes + tool-axis arrow + tilt cone, at the box centre
  for (const auto &oc : c.orientation_constraints)
  {
    geometry_msgs::msg::Pose p;
    p.orientation = oc.orientation;
    if (!c.position_constraints.empty() && !c.position_constraints[0].constraint_region.primitive_poses.empty())
      p.position = c.position_constraints[0].constraint_region.primitive_poses[0].position;

    vt.publishAxis(p, rviz_visual_tools::SMALL, "ori_constraint");   // nominal TCP frame
    vt.publishZArrow(p, rviz_visual_tools::BLUE, rviz_visual_tools::SMALL, 0.05);  // tool axis

    // cone showing the allowed tilt of the tool axis (x/y tolerance)
    const double tilt = std::max(oc.absolute_x_axis_tolerance, oc.absolute_y_axis_tolerance);
    vt.publishCone(p, tilt, rviz_visual_tools::TRANSLUCENT_LIGHT, 0.05);
  }
}


bool WiringServer::planCartesianPath(
    const geometry_msgs::msg::PoseStamped &target_pose,
    moveit::planning_interface::MoveGroupInterface::Plan &plan)
{
  std::vector<geometry_msgs::msg::Pose> waypoints;
  waypoints.push_back(move_group_interface->getCurrentPose().pose);
  waypoints.push_back(target_pose.pose);

  geometry_msgs::msg::Pose current = move_group_interface->getCurrentPose().pose;
  RCLCPP_INFO(this->get_logger(),
              "Current pose — position: (%.3f, %.3f, %.3f)  orientation: (x=%.3f, y=%.3f, z=%.3f, w=%.3f)",
              current.position.x, current.position.y, current.position.z,
              current.orientation.x, current.orientation.y, current.orientation.z, current.orientation.w);

  moveit_msgs::msg::RobotTrajectory trajectory;
  const double eef_step = 0.01;      // max 1cm between waypoints → smooth straight line
  const double jump_threshold = 0.0; // 0 disables joint-space jump detection

  double fraction = move_group_interface->computeCartesianPath(
      waypoints, eef_step, jump_threshold, trajectory);

  bool success = (fraction >= 0.95); // require at least 95% of path planned

  if (success)
  {
    plan.trajectory_ = trajectory;
    moveit_msgs::msg::DisplayTrajectory display_msg;
    display_msg.model_id = move_group_interface->getRobotModel()->getName();
    display_msg.trajectory.push_back(plan.trajectory_);
    display_msg.trajectory_start = plan.start_state_;
    display_traj_pub_->publish(display_msg);
    RCLCPP_INFO(this->get_logger(), "Cartesian plan succeeded (%.1f%% of path)", fraction * 100.0);
  }
  else
  {
    RCLCPP_WARN(this->get_logger(), "Cartesian planning incomplete: %.1f%% achieved", fraction * 100.0);
  }

  return success;
}

bool WiringServer::planPath(moveit::planning_interface::MoveGroupInterface::Plan &plan)
{
  bool success = (move_group_interface->plan(plan) == moveit::core::MoveItErrorCode::SUCCESS);

  move_group_interface->clearPathConstraints();

  if (success)
  {
    moveit_msgs::msg::DisplayTrajectory display_msg;
    display_msg.model_id = move_group_interface->getRobotModel()->getName();
    display_msg.trajectory.push_back(plan.trajectory_);
    display_msg.trajectory_start = plan.start_state_;
    display_traj_pub_->publish(display_msg);
    RCLCPP_INFO(this->get_logger(), "Plan succeeded — trajectory published to /display_planned_path");
  }
  else
  {
    RCLCPP_WARN(this->get_logger(), "Planning failed for requested pose");
  }

  return success;
}

void WiringServer::executePath(moveit::planning_interface::MoveGroupInterface::Plan &plan)
{
  move_group_interface->execute(plan);
}

void WiringServer::wireInsertionService(
    const std::shared_ptr<wiring_node::srv::WireInsert::Request> request,
    std::shared_ptr<wiring_node::srv::WireInsert::Response> response)
{
  RCLCPP_INFO(this->get_logger(), "wireInsertionService: planning to target pose");

  std::vector<geometry_msgs::msg::PoseStamped> pose_in_cabinet_frame_request = request->target_pose;
  std::vector<geometry_msgs::msg::PoseStamped> pose_in_base_link_v;
  geometry_msgs::msg::PoseStamped pose_in_base_link;

  for (int i = 0; i < pose_in_cabinet_frame_request.size() ; i++) // Insert Pose * 2 + 1 Slit pose (first curve) 
  {
      tf2::doTransform(pose_in_cabinet_frame_request[i], pose_in_base_link, transformCabinetFrame);
      // Force TCP Heads down
      pose_in_base_link.pose.orientation.x = 0;
      pose_in_base_link.pose.orientation.y = 1;
      pose_in_base_link.pose.orientation.z = 0;
      pose_in_base_link.pose.orientation.w = 0;
      
      if (i == pose_in_cabinet_frame_request.size()-1 || i == 0 ){ // actual insertion pose vs. the 2 transition poses
         pose_in_base_link.pose.position.z += 0.005;
         pose_in_base_link_v.push_back(pose_in_base_link);
      }
      else if(i == 2){ // transition pose
        pose_in_base_link.pose.position.z += 0.035;
        pose_in_base_link_v.push_back(pose_in_base_link);
        geometry_msgs::msg::PoseStamped slit_pose = pose_in_base_link_v[i];
        double offset = 0.01;
        Eigen::Vector3d p1(pose_in_base_link_v[i-1].pose.position.x, pose_in_base_link_v[i-1].pose.position.y, pose_in_base_link_v[i-1].pose.position.z);
        Eigen::Vector3d p2(pose_in_base_link_v[i].pose.position.x, pose_in_base_link_v[i].pose.position.y, pose_in_base_link_v[i].pose.position.z);
        Eigen::Vector3d direction = (p2 - p1).normalized();
        Eigen::Vector3d target_pos = p2 + direction * offset; 
        slit_pose.pose.position.x = target_pos.x();
        slit_pose.pose.position.y = target_pos.y();
        slit_pose.pose.position.z = target_pos.z();
        // pose_in_base_link_v.push_back(slit_pose); 
        geometry_msgs::msg::PoseStamped slit_insert_pose = slit_pose;
        slit_insert_pose.pose.position.z -= 0.015;
        pose_in_base_link_v.push_back(slit_insert_pose); 

      }else if (i == pose_in_cabinet_frame_request.size() - 3){

          pose_in_base_link.pose.position.z += 0.025; 
          pose_in_base_link_v.push_back(pose_in_base_link);
          // // Add extend Slit pose 
          geometry_msgs::msg::PoseStamped last_pose_in_base_link;
          geometry_msgs::msg::PoseStamped slit_pose = pose_in_base_link_v[i+1];
          tf2::doTransform(pose_in_cabinet_frame_request.back(), last_pose_in_base_link, transformCabinetFrame);
          Eigen::Vector2d p1(slit_pose.pose.position.x, slit_pose.pose.position.y);
          Eigen::Vector2d p2(last_pose_in_base_link.pose.position.x,
                            last_pose_in_base_link.pose.position.y);
          double offset = 0.01;   
          Eigen::Vector2d d = p2 - p1;
          if (d.norm() > 1e-9)           // p1 == p2 has no direction
          {
            Eigen::Vector2d extend_point = p1 + offset * d.normalized();
            slit_pose.pose.position.x = extend_point.x();
            slit_pose.pose.position.y = extend_point.y();
          }
          slit_pose.pose.position.z -= 0.001;
          pose_in_base_link_v.push_back(slit_pose);
        }
        else{
          pose_in_base_link.pose.position.z += 0.025;
          pose_in_base_link_v.push_back(pose_in_base_link);
        }
      }
      auto tf = transformFrameXToFrameY("base_link", "start_frame");
      double z_start = tf.transform.translation.z;   // metres
      // plate center is offset (200mm, 250mm) from cabinet_frame's origin, in cabinet_frame's own axes
      geometry_msgs::msg::PoseStamped plate_center_in_cabinet_frame;
      plate_center_in_cabinet_frame.header.frame_id = "cabinet_frame";
      plate_center_in_cabinet_frame.pose.position.x = 0.2;
      plate_center_in_cabinet_frame.pose.position.y = 0.25;
      plate_center_in_cabinet_frame.pose.position.z = 0.0;
      plate_center_in_cabinet_frame.pose.orientation.w = 1.0;
      geometry_msgs::msg::PoseStamped plate_center;
      tf2::doTransform(plate_center_in_cabinet_frame, plate_center, transformCabinetFrame);
      std::vector<geometry_msgs::msg::PoseStamped> processed_target_pses = global_planner_->processWiringRoute(pose_in_base_link_v, plate_center);
      geometry_msgs::msg::PoseStamped start_pose;
      // Start Vorposition
      start_pose = processed_target_pses.front();
      start_pose.pose.position.z = z_start; 
      processed_target_pses.insert(processed_target_pses.begin(), start_pose); 
      // End Vorposition
      start_pose = processed_target_pses.back();
      start_pose.pose.position.z = z_start; 
      processed_target_pses.push_back(start_pose); 
      // if(request->is_start){
        
      //   for (int i = 0; i < 3 ; i++) // Insert Pose * 2 + 1 Slit pose (first curve) 
      //   {
        //     tf2::doTransform(pose_in_cabinet_frame_request[i], pose_in_base_link, transformCabinetFrame);
  //     // Force TCP Heads down
  //     pose_in_base_link.pose.orientation.x = 0;
  //     pose_in_base_link.pose.orientation.y = 1;
  //     pose_in_base_link.pose.orientation.z = 0;
  //     pose_in_base_link.pose.orientation.w = 0;
      
  //     if (i == 0){ // actual insertion pose vs. the 2 transition poses
  //       pose_in_base_link.pose.position.z += 0.005;
  //     }else{
  //       pose_in_base_link.pose.position.z += 0.035;
  //     }
  //     pose_in_base_link_v.push_back(pose_in_base_link);
  //   }

  //     // Add extend Slit pose 
  //   geometry_msgs::msg::PoseStamped slit_pose = pose_in_base_link_v.back();
  //   double offset = 0.015;
  //   Eigen::Vector3d p1(pose_in_base_link_v[1].pose.position.x, pose_in_base_link_v[1].pose.position.y, pose_in_base_link_v[1].pose.position.z);
  //   Eigen::Vector3d p2(pose_in_base_link_v[2].pose.position.x, pose_in_base_link_v[2].pose.position.y, pose_in_base_link_v[2].pose.position.z);
  //   Eigen::Vector3d direction = (p2 - p1).normalized();
  //   Eigen::Vector3d target_pos = p2 + direction * offset; 
  //   slit_pose.pose.position.x = target_pos.x();
  //   slit_pose.pose.position.y = target_pos.y();
  //   slit_pose.pose.position.z = target_pos.z();
  //   // pose_in_base_link_v.push_back(slit_pose); 
  //   geometry_msgs::msg::PoseStamped slit_insert_pose = slit_pose;
  //   slit_insert_pose.pose.position.z -= 0.015;
  //   pose_in_base_link_v.push_back(slit_insert_pose); 
  // }

  // else{

  //   for (int i = 0; i < pose_in_cabinet_frame_request.size() ; i++) // Insert Pose * 2 + 1 Slit pose (first curve) 
  //   {
  //     tf2::doTransform(pose_in_cabinet_frame_request[i], pose_in_base_link, transformCabinetFrame);
  //     // Force TCP Heads down
  //     pose_in_base_link.pose.orientation.x = 0;
  //     pose_in_base_link.pose.orientation.y = 1;
  //     pose_in_base_link.pose.orientation.z = 0;
  //     pose_in_base_link.pose.orientation.w = 0;
      
  //     if (i == pose_in_cabinet_frame_request.size()-1){ // actual insertion pose vs. the 2 transition poses
  //        pose_in_base_link.pose.position.z += 0.005;
  //     }else{
  //        pose_in_base_link.pose.position.z += 0.035;
  //     }
  //     pose_in_base_link_v.push_back(pose_in_base_link);
  //   }
  // }
  // auto tf = transformFrameXToFrameY("base_link", "start_frame");
  // double z_start = tf.transform.translation.z;   // metres

  // std::vector<geometry_msgs::msg::PoseStamped> processed_target_pses = global_planner_->processWiringRoute(pose_in_base_link_v);
  // geometry_msgs::msg::PoseStamped start_pose;

  // if(request->is_start){
  //   start_pose = processed_target_pses.front();
  // }else{
  //   if (!processed_target_pses.empty())
  //       processed_target_pses.erase(processed_target_pses.begin(), processed_target_pses.end() - 1);   // only the last element is left
  //   start_pose = processed_target_pses.back();
  // }
  // // Add start point  for both pre and post insertion same orientation as the collision free pose
  // start_pose.pose.position.z = z_start; 
  // processed_target_pses.insert(processed_target_pses.begin(), start_pose); 


  visualizePath(processed_target_pses, "WireInsertionPath");

  moveit_task_constructor_msgs::msg::Solution solution = wireInsertionMTC(processed_target_pses, request->is_start);
    // Convert back to base Frame
  geometry_msgs::msg::TransformStamped transformStampedRefFrame_ = transformFrameXToFrameY("reference_frame","base_link");
  std::vector<geometry_msgs::msg::PoseStamped> pose_in_ref_frame_v;

  for (const auto &subPath : processed_target_pses)
  {
    geometry_msgs::msg::PoseStamped pose_in_referece_frame;
    tf2::doTransform(subPath, pose_in_referece_frame, transformStampedRefFrame_);
    pose_in_ref_frame_v.push_back(pose_in_referece_frame);
  }

  const std::vector<wiring_node::msg::StagePoses> stagesPose = convertJointTrajToPoseTraj(solution, "reference_frame");

  response->solution = solution;
  response->stage_pose_solution = stagesPose;


  if (solution.sub_trajectory.empty())
  {
    response->success = false;
    response->message = "Wire insertion MTC task incompleted";
  }
  else
  {
    response->success = true;
    response->message = "Wire insertion MTC task completed";
    visualizeSolution(stagesPose, "WireInsertion");
    
  }
  return;
}

std::unique_ptr<moveit::task_constructor::Stage> WiringServer::makeYawCandidates(
    const std::string &name,
    const geometry_msgs::msg::PoseStamped &pose,
    const std::vector<double> &yaws_deg,
    moveit::task_constructor::Stage *monitored)
{
  namespace mtc = moveit::task_constructor;
  auto alts = std::make_unique<mtc::Alternatives>(name);

  Eigen::Quaterniond q0;
  tf2::fromMsg(pose.pose.orientation, q0);

  for (double yaw : yaws_deg)
  {
    geometry_msgs::msg::PoseStamped p = pose;
    // rotate about the TCP's own z axis -> tool keeps pointing down, assume TCP already points downwards
    p.pose.orientation = tf2::toMsg(q0 * Eigen::AngleAxisd(yaw * M_PI / 180.0, Eigen::Vector3d::UnitZ()));

    auto gen = std::make_unique<mtc::stages::GeneratePose>(name + " pose " + std::to_string(int(yaw)));
    gen->setPose(p);
    gen->setMonitoredStage(monitored);

    auto ik = std::make_unique<mtc::stages::ComputeIK>(name + " IK " + std::to_string(int(yaw)), std::move(gen));
    ik->setGroup(arm_group_name);
    ik->setIKFrame(tcp);
    ik->setMaxIKSolutions(2);
    ik->setMinSolutionDistance(1.0);
    ik->properties().configureInitFrom(mtc::Stage::INTERFACE, {"target_pose"});

    alts->add(std::move(ik));
  }
  return alts;
}

moveit_task_constructor_msgs::msg::Solution WiringServer::wireInsertionMTC(
     std::vector<geometry_msgs::msg::PoseStamped> &target_pose, bool is_start)
{
  namespace mtc = moveit::task_constructor;
  mtc::Task task;
  task.enableIntrospection();

  task.stages()->setName("wire_insertion");
  task.setRobotModel(move_group_interface->getRobotModel());

  // Set task properties
  task.setProperty("group", arm_group_name);
  task.setProperty("ik_frame", tcp);


// Disable warnings for this line, as it's a variable that's set but not used
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
  mtc::Stage *current_state_ptr = nullptr;
#pragma GCC diagnostic pop

    // Stage 1: capture current robot state
    auto stage_state_current = std::make_unique<mtc::stages::CurrentState>("current state");
    current_state_ptr = stage_state_current.get();
    task.add(std::move(stage_state_current));

    if(is_start){
      // Stage 2: Approach the start pose
      {
        auto stage = std::make_unique<mtc::stages::MoveTo>("start position", pipeline_planner);
        stage->setGroup(arm_group_name);
        geometry_msgs::msg::PoseStamped approach_pose = target_pose[0]; // start pose
        stage->setIKFrame(tcp);                              // converts the string correctly
        stage->setGoal(approach_pose);
        stage->setTimeout(60.0);
        task.add(std::move(stage));
      }
      
      // Stage 3: Approach the terminal block
      {
        auto stage = std::make_unique<mtc::stages::MoveTo>("approach", cartesian_planner);
        stage->setGroup(arm_group_name);
        target_pose[1].pose.position.z += 0.01; // Insertion pose
        geometry_msgs::msg::PoseStamped approach_pose = target_pose[1];
        stage->setIKFrame(tcp);                              // converts the string correctly
        stage->setGoal(approach_pose);
        stage->setTimeout(60.0);
        task.add(std::move(stage));
      }
    }else{
      // Stage 3: Approach the terminal block
      {
        auto stage = std::make_unique<mtc::stages::MoveTo>("approach", cartesian_planner);
        stage->setGroup(arm_group_name);
        target_pose[1].pose.position.z += 0.01; // Insertion pose
        geometry_msgs::msg::PoseStamped approach_pose = target_pose[target_pose.size()-2];
        stage->setIKFrame(tcp);                              // converts the string correctly
        stage->setGoal(approach_pose);
        stage->setTimeout(60.0);
        task.add(std::move(stage));
      }
    }
    // 4) Insertion block
    {
      auto insert = std::make_unique<mtc::SerialContainer>("insert wire");

      // 4a) Blindly insert the wire with offset of vector.z
      {
        auto stage = std::make_unique<mtc::stages::MoveRelative>("insert", cartesian_planner);
        stage->setGroup(arm_group_name);
        stage->setIKFrame(tcp);                              // converts the string correctly
        geometry_msgs::msg::Vector3Stamped dir;
        dir.header.frame_id = "base_link";
        dir.vector.z = -0.01;
        stage->setTimeout(60.0);
        stage->setDirection(dir);
        insert->insert(std::move(stage));
      }
      // 4b) Rise Up
      {
        auto stage = std::make_unique<mtc::stages::MoveRelative>("retrieve", cartesian_planner);
        stage->setGroup(arm_group_name);
        stage->setIKFrame(tcp);                              // converts the string correctly
        geometry_msgs::msg::Vector3Stamped dir;
        dir.header.frame_id = "base_link";
        dir.vector.z = 0.01;
        stage->setDirection(dir);
        stage->setTimeout(60.0);
        insert->insert(std::move(stage));
      }
      task.add(std::move(insert));
    }

    if(!is_start){
      // retrieve the to the start plane
      {
        auto stage = std::make_unique<mtc::stages::MoveTo>("retrieve", cartesian_planner);
        stage->setGroup(arm_group_name);
        geometry_msgs::msg::PoseStamped retrieve_pose = target_pose.back();
        stage->setIKFrame(tcp);                              // converts the string correctly
        stage->setGoal(retrieve_pose);
        stage->setTimeout(60.0);
        task.add(std::move(stage));
      }
    }
    else{

      //Transition to the canal
      {
        auto stage = std::make_unique<mtc::stages::MoveTo>("transition terminal", cartesian_planner);
        stage->setGroup(arm_group_name);
        geometry_msgs::msg::PoseStamped approach_pose = target_pose[2]; // transition pose above terminal
        stage->setIKFrame(tcp);                              // converts the string correctly
        stage->setGoal(approach_pose);
        stage->setTimeout(60.0);
        task.add(std::move(stage));
      }

      {
        auto stage = std::make_unique<mtc::stages::MoveTo>("transition wire duct", cartesian_planner);
        stage->setGroup(arm_group_name);
        geometry_msgs::msg::PoseStamped approach_pose = target_pose[3]; // transition pose above canal
        stage->setIKFrame(tcp);                              // converts the string correctly
        stage->setGoal(approach_pose);
        stage->setTimeout(60.0);
        task.add(std::move(stage));
      }
      {
        auto stage = std::make_unique<mtc::stages::MoveTo>("Insert in slit", cartesian_planner);
        stage->setGroup(arm_group_name);
        geometry_msgs::msg::PoseStamped approach_pose = target_pose[4]; // transition pose above canal
        stage->setIKFrame(tcp);                              // converts the string correctly
        stage->setGoal(approach_pose);
        stage->setTimeout(60.0);
        task.add(std::move(stage));
      }

    }
    // Plan — solutions are sent to RViz automatically for preview
    try
    {
      task.init();
    }
    catch (mtc::InitStageException &e)
    {
      RCLCPP_ERROR(this->get_logger(), "MTC planning Error");
      RCLCPP_ERROR(this->get_logger(), e.what());

      return moveit_task_constructor_msgs::msg::Solution();
    }

  // 3. Plan
  if (!task.plan(2))
  {
    RCLCPP_ERROR(this->get_logger(), "MTC planning failed");
    return moveit_task_constructor_msgs::msg::Solution();
  }

  // 4. Execute
  const auto solution = task.solutions().front();
  auto &introspection = task.introspection();
  RCLCPP_INFO(this->get_logger(), "MTC plan succeeded — executing");
  task.execute(*solution);
  introspection.publishSolution(*solution); // Broadcast the best solution

  moveit_task_constructor_msgs::msg::Solution solution_msg;
  solution->toMsg(solution_msg, &introspection);

  return solution_msg;
}

void WiringServer::wireRoutingService(
    const std::shared_ptr<wiring_node::srv::PlanPath::Request> request,
    std::shared_ptr<wiring_node::srv::PlanPath::Response> response)
{

  RCLCPP_INFO(this->get_logger(), "wireRoutingService: planning to target poses");
  // std::vector<geometry_msgs::msg::PoseStamped> pose_in_base_link_v;
  // for (size_t i = 0; i < request->target_pose.size()-2; i++) // Skip last insertion Points
  // {
  //   geometry_msgs::msg::PoseStamped pose_in_base_link;
  //   tf2::doTransform(request->target_pose[i], pose_in_base_link, transformCabinetFrame);
  //   // Force TCP Heads down
  //   pose_in_base_link.pose.orientation.x = 0;
  //   pose_in_base_link.pose.orientation.y = 1;
  //   pose_in_base_link.pose.orientation.z = 0;
  //   pose_in_base_link.pose.orientation.w = 0;
  //   if(i == request->target_pose.size()-3){
  //     pose_in_base_link.pose.position.z += 0.030; 
  //   }else{
  //     pose_in_base_link.pose.position.z += 0.025; 
  //   }
  //   pose_in_base_link_v.push_back(pose_in_base_link);
  // }
  //   // Add extend Slit pose 
  // geometry_msgs::msg::PoseStamped last_pose_in_base_link;
    
  // geometry_msgs::msg::PoseStamped slit_pose = pose_in_base_link_v.back();
  // tf2::doTransform(request->target_pose.back(), last_pose_in_base_link, transformCabinetFrame);

  // Eigen::Vector2d p1(slit_pose.pose.position.x, slit_pose.pose.position.y);
  // Eigen::Vector2d p2(last_pose_in_base_link.pose.position.x,
  //                   last_pose_in_base_link.pose.position.y);

  // const double offset = 0.01;   // 5 mm
  // Eigen::Vector2d d = p2 - p1;
  // if (d.norm() > 1e-9)           // p1 == p2 has no direction
  // {
  //   Eigen::Vector2d extend_point = p1 + offset * d.normalized();
  //   slit_pose.pose.position.x = extend_point.x();
  //   slit_pose.pose.position.y = extend_point.y();
  // }
  // slit_pose.pose.position.z -= 0.001;
  // pose_in_base_link_v.push_back(slit_pose);
  std::vector<geometry_msgs::msg::PoseStamped> pose_in_cabinet_frame_request = request->target_pose;
  std::vector<geometry_msgs::msg::PoseStamped> pose_in_base_link_v;
  geometry_msgs::msg::PoseStamped pose_in_base_link;

  for (int i = 0; i < pose_in_cabinet_frame_request.size() ; i++) // Insert Pose * 2 + 1 Slit pose (first curve) 
  {
      tf2::doTransform(pose_in_cabinet_frame_request[i], pose_in_base_link, transformCabinetFrame);
      // Force TCP Heads down
      pose_in_base_link.pose.orientation.x = 0;
      pose_in_base_link.pose.orientation.y = 1;
      pose_in_base_link.pose.orientation.z = 0;
      pose_in_base_link.pose.orientation.w = 0;
      
      if (i == pose_in_cabinet_frame_request.size()-1 || i == 0 ){ // actual insertion pose vs. the 2 transition poses
         pose_in_base_link.pose.position.z += 0.005;
         pose_in_base_link_v.push_back(pose_in_base_link);
      }
      else if(i == 2){ // transition pose
        pose_in_base_link.pose.position.z += 0.035;
        pose_in_base_link_v.push_back(pose_in_base_link);
        geometry_msgs::msg::PoseStamped slit_pose = pose_in_base_link_v[i];
        double offset = 0.01;
        Eigen::Vector3d p1(pose_in_base_link_v[i-1].pose.position.x, pose_in_base_link_v[i-1].pose.position.y, pose_in_base_link_v[i-1].pose.position.z);
        Eigen::Vector3d p2(pose_in_base_link_v[i].pose.position.x, pose_in_base_link_v[i].pose.position.y, pose_in_base_link_v[i].pose.position.z);
        Eigen::Vector3d direction = (p2 - p1).normalized();
        Eigen::Vector3d target_pos = p2 + direction * offset; 
        slit_pose.pose.position.x = target_pos.x();
        slit_pose.pose.position.y = target_pos.y();
        slit_pose.pose.position.z = target_pos.z();
        // pose_in_base_link_v.push_back(slit_pose); 
        geometry_msgs::msg::PoseStamped slit_insert_pose = slit_pose;
        slit_insert_pose.pose.position.z -= 0.015;
        pose_in_base_link_v.push_back(slit_insert_pose); 

      }else if (i == pose_in_cabinet_frame_request.size() - 3){

          pose_in_base_link.pose.position.z += 0.025; 
          pose_in_base_link_v.push_back(pose_in_base_link);
          // // Add extend Slit pose 
          geometry_msgs::msg::PoseStamped last_pose_in_base_link;
          geometry_msgs::msg::PoseStamped slit_pose = pose_in_base_link_v[i+1];
          tf2::doTransform(pose_in_cabinet_frame_request.back(), last_pose_in_base_link, transformCabinetFrame);
          Eigen::Vector2d p1(slit_pose.pose.position.x, slit_pose.pose.position.y);
          Eigen::Vector2d p2(last_pose_in_base_link.pose.position.x,
                            last_pose_in_base_link.pose.position.y);
          double offset = 0.01;   
          Eigen::Vector2d d = p2 - p1;
          if (d.norm() > 1e-9)           // p1 == p2 has no direction
          {
            Eigen::Vector2d extend_point = p1 + offset * d.normalized();
            slit_pose.pose.position.x = extend_point.x();
            slit_pose.pose.position.y = extend_point.y();
          }
          slit_pose.pose.position.z -= 0.001;
          pose_in_base_link_v.push_back(slit_pose);
        }else{
          pose_in_base_link.pose.position.z += 0.025;
          pose_in_base_link_v.push_back(pose_in_base_link);
        }
      }

  // densify any consecutive pair whose distance exceeds kDensifyMinDistance,
  // so no single Cartesian hop has to cover more than that much distance at once
  {
    constexpr int kIntermediatePointsPerSegment = 2;   // tune as needed
    constexpr double kDensifyMinDistance = 0.07;       // metres (70mm)

    const size_t n = pose_in_base_link_v.size();

    std::vector<geometry_msgs::msg::PoseStamped> densified;
    densified.reserve(n * (kIntermediatePointsPerSegment + 1));

    for (size_t i = 0; i + 1 < n; ++i)
    {
      densified.push_back(pose_in_base_link_v[i]);

      const double dx = pose_in_base_link_v[i + 1].pose.position.x - pose_in_base_link_v[i].pose.position.x;
      const double dy = pose_in_base_link_v[i + 1].pose.position.y - pose_in_base_link_v[i].pose.position.y;
      const double dz = pose_in_base_link_v[i + 1].pose.position.z - pose_in_base_link_v[i].pose.position.z;
      const double dist = std::sqrt(dx * dx + dy * dy + dz * dz);

      if (dist > kDensifyMinDistance)
      {
        std::vector<geometry_msgs::msg::PoseStamped> mids =
            insertIntermediatePoints(pose_in_base_link_v[i], pose_in_base_link_v[i + 1], kIntermediatePointsPerSegment);
        densified.insert(densified.end(), mids.begin(), mids.end());
      }
    }
    if (n > 0)
      densified.push_back(pose_in_base_link_v.back());
    pose_in_base_link_v = std::move(densified);
  }

  auto tf = transformFrameXToFrameY("base_link", "start_frame");
  double z_start = tf.transform.translation.z;   // metres
  // plate center is offset (200mm, 250mm) from cabinet_frame's origin, in cabinet_frame's own axes
  geometry_msgs::msg::PoseStamped plate_center_in_cabinet_frame;
  plate_center_in_cabinet_frame.header.frame_id = "cabinet_frame";
  plate_center_in_cabinet_frame.pose.position.x = 0.2;
  plate_center_in_cabinet_frame.pose.position.y = 0.25;
  plate_center_in_cabinet_frame.pose.position.z = 0.0;
  plate_center_in_cabinet_frame.pose.orientation.w = 1.0;
  geometry_msgs::msg::PoseStamped plate_center;
  tf2::doTransform(plate_center_in_cabinet_frame, plate_center, transformCabinetFrame);
  std::vector<geometry_msgs::msg::PoseStamped> processed_target_pses = global_planner_->processWiringRoute(pose_in_base_link_v, plate_center);
  geometry_msgs::msg::PoseStamped start_pose;
  // Start Vorposition
  start_pose = processed_target_pses.front();
  start_pose.pose.position.z = z_start; 
  processed_target_pses.insert(processed_target_pses.begin(), start_pose); 
  // End Vorposition
  start_pose = processed_target_pses.back();
  start_pose.pose.position.z = z_start; 
  processed_target_pses.push_back(start_pose); 

  visualizePath(processed_target_pses, "RoutingPath");
    // transform it into base_link so MoveIt can plan to it
  moveit_task_constructor_msgs::msg::Solution solution = wireRoutingServiceMTC(processed_target_pses);
  const std::vector<wiring_node::msg::StagePoses> stagesPose = convertJointTrajToPoseTraj(solution, "reference_frame");

  response->solution = solution;
  response->stage_pose_solution = stagesPose;

  if (solution.sub_trajectory.empty())
  {
    response->success = false;
    response->message = "Wire Routing MTC task incompleted";
  }
  else
  {
    response->success = true;
    visualizeSolution(stagesPose, "WireRouting");
    response->message = "Wire Routing MTC task completed";
  }
}


moveit_task_constructor_msgs::msg::Solution WiringServer::wireRoutingServiceMTC( std::vector<geometry_msgs::msg::PoseStamped> &target_poses)
{

  RCLCPP_INFO(this->get_logger(), "wireRoutingService called");

  namespace mtc = moveit::task_constructor;
  mtc::Task task;
  task.stages()->setName("wire_wiring");
  task.setRobotModel(move_group_interface->getRobotModel());
  // Set task properties
  task.setProperty("group", arm_group_name);
  task.setProperty("ik_frame", tcp);

  if (target_poses.size() < 2)
  {
    RCLCPP_ERROR(this->get_logger(), "Need at least 2 poses for routing");
    return moveit_task_constructor_msgs::msg::Solution();
  }
  // Disable warnings for this line, as it's a variable that's set but not used
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wunused-but-set-variable"
    mtc::Stage *current_state_ptr = nullptr;
  #pragma GCC diagnostic pop

  // Stage 1: capture current robot state
  auto stage_state_current = std::make_unique<mtc::stages::CurrentState>("current state");
  current_state_ptr = stage_state_current.get();
  task.add(std::move(stage_state_current));

  // {
  //   auto stage = std::make_unique<mtc::stages::MoveTo>("rotate in place", cartesian_planner);
  //   stage->setGroup(arm_group_name);
  //   stage->setIKFrame(tcp);

  //   geometry_msgs::msg::PoseStamped rotate_pose = move_group_interface->getCurrentPose(tcp);  // same position as right now
  //   rotate_pose.pose.orientation.x = target_poses[6].pose.orientation.x;
  //   rotate_pose.pose.orientation.y = target_poses[6].pose.orientation.y;
  //   rotate_pose.pose.orientation.z = target_poses[6].pose.orientation.z;
  //   rotate_pose.pose.orientation.w = target_poses[6].pose.orientation.w;

  //   stage->setGoal(rotate_pose);
  //   stage->setTimeout(60.0);
  //   task.add(std::move(stage));
  // }

  // Stage 3: Move along sub paths
  constexpr double kMaxOrientationJumpRad = 20.0 * M_PI / 180.0;   // above this, split translate from rotate
  for (size_t i = 6; i < target_poses.size() - 3; i++) // Skip Both insertion Points Start and End
  {
    Eigen::Quaterniond q_prev, q_next;
    tf2::fromMsg(target_poses[i - 1].pose.orientation, q_prev);
    tf2::fromMsg(target_poses[i].pose.orientation, q_next);
    const double orientation_gap = q_prev.angularDistance(q_next);

    if (orientation_gap > kMaxOrientationJumpRad)
    {
      // large reorientation (e.g. a corner): translate first while keeping the
      // OLD orientation, then rotate in place at the new position - never combine
      // a big rotation with translation in a single Cartesian hop
      {
        auto stage = std::make_unique<mtc::stages::MoveTo>("wiring" + std::to_string(i) + "_translate", cartesian_planner);
        stage->setGroup(arm_group_name);
        stage->setIKFrame(tcp);
        stage->setTimeout(60.0);

        geometry_msgs::msg::PoseStamped translate_pose = target_poses[i];
        translate_pose.pose.orientation = target_poses[i - 1].pose.orientation;   // keep old heading
        stage->setGoal(translate_pose);
        task.add(std::move(stage));
      }
      // {
      //   auto stage = std::make_unique<mtc::stages::MoveTo>("wiring" + std::to_string(i) + "_rotate", cartesian_planner);
      //   stage->setGroup(arm_group_name);
      //   stage->setIKFrame(tcp);
      //   stage->setTimeout(60.0);
      //   stage->setGoal(target_poses[i]);   // same position, new orientation
      //   task.add(std::move(stage));
      // }
    }
    else
    {
      auto stage = std::make_unique<mtc::stages::MoveTo>("wiring" + std::to_string(i), cartesian_planner);
      stage->setGroup(arm_group_name);
      stage->setIKFrame(tcp);
      stage->setTimeout(60.0);
      stage->setGoal(target_poses[i]);
      task.add(std::move(stage));
    }
  }
  try
  {
    task.init();
  }
  catch (mtc::InitStageException &e)
  {
    RCLCPP_ERROR(this->get_logger(), "MTC planning Error");
    RCLCPP_ERROR(this->get_logger(), e.what());
    return moveit_task_constructor_msgs::msg::Solution();
  }
  // 3. Plan
  if (!task.plan(2))
  {
    RCLCPP_ERROR(this->get_logger(), "MTC planning failed");
    return moveit_task_constructor_msgs::msg::Solution();
  }
  // 4. Execute
  const auto solution = task.solutions().front();
  auto &introspection = task.introspection();
  RCLCPP_INFO(this->get_logger(), "MTC plan succeeded — executing");
  task.execute(*solution);
  introspection.publishSolution(*solution); // Broadcast the best solution

  moveit_task_constructor_msgs::msg::Solution solution_msg;
  solution->toMsg(solution_msg, &introspection);

  RCLCPP_INFO(this->get_logger(), "Total Subtrajectory: %zu points",
              solution_msg.sub_trajectory.size());
  return solution_msg;
}

int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);

  rclcpp::NodeOptions options;
  options.automatically_declare_parameters_from_overrides(true);
  std::shared_ptr<WiringServer> node = std::make_shared<WiringServer>(options);
  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(node);
  std::thread spin_thread([&executor]()
                          { executor.spin(); });

  node->init();

  spin_thread.join();
  rclcpp::shutdown();
  return 0;
}