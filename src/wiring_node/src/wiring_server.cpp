#include "wiring_node/wiring_server.hpp"
#include <Eigen/Geometry>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <moveit_msgs/msg/collision_object.hpp>
#include <moveit_msgs/msg/planning_scene.hpp>
#include <moveit_msgs/msg/robot_trajectory.hpp>
#include <moveit_task_constructor_msgs/msg/solution.hpp>
#include <shape_msgs/msg/mesh.hpp>
#include <geometric_shapes/shapes.h>
#include <geometric_shapes/mesh_operations.h>
#include <geometric_shapes/shape_operations.h>
#include <tf2_ros/static_transform_broadcaster.h>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <tf2_ros/buffer.h>
#include <tf2_ros/transform_listener.h>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
#include <chrono>
#include <thread>

WiringServer::WiringServer(const rclcpp::NodeOptions & options)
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

  RCLCPP_INFO(this->get_logger(), "WiringServer ready.");
}

geometry_msgs::msg::TransformStamped WiringServer::transformCabinetFrameToBaseLink(){

    try {
      transformCabinetFrame = tf_buffer_->lookupTransform("base_link", "cabinet_frame", tf2::TimePointZero);
    } catch (const tf2::TransformException & ex) {
      RCLCPP_WARN(this->get_logger(), "Transform failed: %s", ex.what());
    }
    return transformCabinetFrame;
}
void WiringServer::init()
{
  move_group_interface = std::make_shared<moveit::planning_interface::MoveGroupInterface>(
    shared_from_this(), "gp7_arm");
  tf_buffer_ = std::make_shared<tf2_ros::Buffer>(this->get_clock());
  tf_listener_ = std::make_shared<tf2_ros::TransformListener>(*tf_buffer_);

  namespace mtc = moveit::task_constructor;
  pipeline_planner = std::make_shared<mtc::solvers::PipelinePlanner>(shared_from_this(), "ompl");
  pipeline_planner->setMaxVelocityScalingFactor(0.3);
  pipeline_planner->setMaxAccelerationScalingFactor(0.3);
  cartesian_planner = std::make_shared<mtc::solvers::CartesianPath>();
  cartesian_planner->setMaxVelocityScalingFactor(0.05);
  cartesian_planner->setMaxAccelerationScalingFactor(0.05);
  cartesian_planner->setStepSize(0.01);
  cartesian_planner->setMinFraction(0.95); 
  frame_id = move_group_interface->getPlanningFrame();

  auto pose_msg = geometry_msgs::msg::PoseStamped();
  pose_msg.header.frame_id = "base_link";
  pose_msg.pose.position.x = 0.25;
  pose_msg.pose.position.y = 0.0;
  pose_msg.pose.position.z = 0.0;

  addCabinetToScene(pose_msg);

  auto transformCabinetFrame_ = transformCabinetFrameToBaseLink();

  RCLCPP_INFO(this->get_logger(), "MoveGroupInterface and planners initialised");
}

void WiringServer::addCabinetToScene(const geometry_msgs::msg::PoseStamped & target_pose)
{

  moveit::planning_interface::PlanningSceneInterface planning_scene_interface;
  moveit_msgs::msg::CollisionObject cabinet;
  cabinet.id = "cabinet";
  cabinet.header.frame_id = frame_id;

  const std::string cabinet_mesh_path =
    "file:///root/ros2_ws/ControlCabinetAutomation/install/assembly_schaltschrank_description"
    "/share/assembly_schaltschrank_description/meshes/base_link.stl";
  shapes::Mesh * mesh = shapes::createMeshFromResource(
      cabinet_mesh_path,
      Eigen::Vector3d(0.001, 0.001, 0.001)  // mm → m
  );
  if (!mesh) {
      RCLCPP_ERROR(this->get_logger(), "Failed to load cabinet mesh from: %s", cabinet_mesh_path.c_str());
      return;
  }
  shape_msgs::msg::Mesh cabinet_mesh_msg;
  shapes::ShapeMsg cabinet_shape_msg;
  shapes::constructMsgFromShape(mesh, cabinet_shape_msg);
  cabinet_mesh_msg = boost::get<shape_msgs::msg::Mesh>(cabinet_shape_msg);
  delete mesh;

  cabinet.meshes.push_back(cabinet_mesh_msg);

  geometry_msgs::msg::Pose pose;
  pose.position.x = target_pose.pose.position.x;   
  pose.position.y = target_pose.pose.position.y;
  pose.position.z = target_pose.pose.position.z;
  cabinet.mesh_poses.push_back(pose);

  cabinet.operation = moveit_msgs::msg::CollisionObject::ADD;

  moveit_msgs::msg::ObjectColor cabinet_color;
  cabinet_color.id = cabinet.id;
  cabinet_color.color.r = 0.0f;
  cabinet_color.color.g = 0.6f;
  cabinet_color.color.b = 1.0f;
  cabinet_color.color.a = 1.0f;

  planning_scene_interface.applyCollisionObjects({cabinet}, {cabinet_color});

  if (!tf_broadcaster_) {
    tf_broadcaster_ = std::make_shared<tf2_ros::StaticTransformBroadcaster>(this);
  }

  geometry_msgs::msg::TransformStamped tf_msg;
  tf_msg.header.stamp = this->now();
  tf_msg.header.frame_id = frame_id;
  tf_msg.child_frame_id = "cabinet_frame";
  tf_msg.transform.translation.x = pose.position.x;
  tf_msg.transform.translation.y = pose.position.y;
  tf_msg.transform.translation.z = pose.position.z;
  tf_broadcaster_->sendTransform(tf_msg);

  RCLCPP_INFO(this->get_logger(), "Cabinet added to planning scene");

}

bool WiringServer::planCartesianPath(
  const geometry_msgs::msg::PoseStamped & target_pose,
  moveit::planning_interface::MoveGroupInterface::Plan & plan)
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

  if (success) {
    plan.trajectory_ = trajectory;
    moveit_msgs::msg::DisplayTrajectory display_msg;
    display_msg.model_id = move_group_interface->getRobotModel()->getName();
    display_msg.trajectory.push_back(plan.trajectory_);
    display_msg.trajectory_start = plan.start_state_;
    display_traj_pub_->publish(display_msg);
    RCLCPP_INFO(this->get_logger(), "Cartesian plan succeeded (%.1f%% of path)", fraction * 100.0);
  } else {
    RCLCPP_WARN(this->get_logger(), "Cartesian planning incomplete: %.1f%% achieved", fraction * 100.0);
  }

  return success;
}

bool WiringServer::planPath(moveit::planning_interface::MoveGroupInterface::Plan & plan)
{
  bool success = (move_group_interface->plan(plan) == moveit::core::MoveItErrorCode::SUCCESS);

  move_group_interface->clearPathConstraints();

  if (success) {
    moveit_msgs::msg::DisplayTrajectory display_msg;
    display_msg.model_id = move_group_interface->getRobotModel()->getName();
    display_msg.trajectory.push_back(plan.trajectory_);
    display_msg.trajectory_start = plan.start_state_;
    display_traj_pub_->publish(display_msg);
    RCLCPP_INFO(this->get_logger(), "Plan succeeded — trajectory published to /display_planned_path");
  } else {
    RCLCPP_WARN(this->get_logger(), "Planning failed for requested pose");
  }

  return success;
}

void WiringServer::executePath(moveit::planning_interface::MoveGroupInterface::Plan & plan){
    move_group_interface->execute(plan);
}

void WiringServer::wireInsertionService(
  const std::shared_ptr<wiring_node::srv::WireInsert::Request> request,
  std::shared_ptr<wiring_node::srv::WireInsert::Response> response)
{
  RCLCPP_INFO(this->get_logger(), "wireInsertionService: planning to target pose");

  // transform it into base_link so MoveIt can plan to it
  geometry_msgs::msg::PoseStamped pose_in_base_link;
  tf2::doTransform(request->target_pose, pose_in_base_link, transformCabinetFrame);

  std::vector<moveit_msgs::msg::RobotTrajectory> trajectories = wireInsertionMTC(pose_in_base_link);

  if (trajectories.empty()){
    response->success = false;
    response->trajectories = trajectories;
    response->message = "Wire insertion MTC task incompleted";
  }else{
    response->success = true;
    response->trajectories = trajectories;
    response->message = "Wire insertion MTC task completed";
  }
  return;
}

std::vector<moveit_msgs::msg::RobotTrajectory> WiringServer::wireInsertionMTC(
  const geometry_msgs::msg::PoseStamped & target_pose)
{
  namespace mtc = moveit::task_constructor;
  mtc::Task task;
  task.enableIntrospection();

  task.stages()->setName("wire_insertion");
  task.setRobotModel(move_group_interface->getRobotModel());

  // Set task properties
  task.setProperty("group", arm_group_name);
  task.setProperty("ik_frame", tool_frame);
  
  std::vector<moveit_msgs::msg::RobotTrajectory> trajectories;
  // Disable warnings for this line, as it's a variable that's set but not used 
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wunused-but-set-variable"
    mtc::Stage* current_state_ptr = nullptr; 
  #pragma GCC diagnostic pop

  // Stage 1: capture current robot state
  auto stage_state_current = std::make_unique<mtc::stages::CurrentState>("current state");
  current_state_ptr = stage_state_current.get();
  task.add(std::move(stage_state_current));
  // Stage 2: move to approach pose (5cm above target, tool pointing down)
  {
    auto stage = std::make_unique<mtc::stages::MoveTo>("approach", pipeline_planner);
    stage->setGroup(arm_group_name);

    geometry_msgs::msg::PoseStamped approach_pose = target_pose;
    
    approach_pose.pose.position.z += 0.05; // 5cm above insertion point

    stage->setIKFrame(tool_frame);
    stage->setGoal(approach_pose);
    task.add(std::move(stage));
  }

  // Stage 3: move straight down 5cm for insertion (Cartesian, world -Z)
  {
    auto stage = std::make_unique<mtc::stages::MoveRelative>("insert", cartesian_planner);
    stage->setGroup(arm_group_name);
    stage->setIKFrame(tool_frame);

    geometry_msgs::msg::Vector3Stamped direction;
    direction.header.frame_id = "base_link";
    direction.vector.z = -0.05;

    stage->setDirection(direction);
    task.add(std::move(stage));
  }

  // Stage 4: retract straight back up
  {
    auto stage = std::make_unique<mtc::stages::MoveRelative>("retract", cartesian_planner);
    stage->setGroup(arm_group_name);
    stage->setIKFrame(tool_frame);

    geometry_msgs::msg::Vector3Stamped direction;
    direction.header.frame_id = "base_link";
    direction.vector.z = 0.05;

    stage->setDirection(direction);
    task.add(std::move(stage));
  }

  // Plan — solutions are sent to RViz automatically for preview
  try
  {
    task.init();
  }
  catch (mtc::InitStageException& e)
  {
    RCLCPP_ERROR(this->get_logger(), "MTC planning Error");
    return {};
  }

  // 3. Plan
  if (!task.plan(5)) {
    RCLCPP_ERROR(this->get_logger(), "MTC planning failed");
    return {};
  }

  // 4. Execute
  const auto  solution = task.solutions().front();
  auto& introspection = task.introspection();
  RCLCPP_INFO(this->get_logger(), "MTC plan succeeded — executing");
  task.execute(*solution);
  introspection.publishSolution(*solution); // Broadcast the best solution
  
  moveit_task_constructor_msgs::msg::Solution solution_msg;
  solution->toMsg(solution_msg, &introspection);

  for (const auto& sub_traj : solution_msg.sub_trajectory) {
    const moveit_msgs::msg::RobotTrajectory& traj = sub_traj.trajectory;
    RCLCPP_INFO(get_logger(), "stage %u: %zu points",
                sub_traj.info.stage_id, traj.joint_trajectory.points.size());
    // traj.joint_trajectory / traj.multi_dof_joint_trajectory is the actual path'
    trajectories.push_back(sub_traj.trajectory);
  }
  return trajectories;
}

void WiringServer::wireRoutingService(
  const std::shared_ptr<wiring_node::srv::PlanPath::Request> request,
  std::shared_ptr<wiring_node::srv::PlanPath::Response> response)
{
  RCLCPP_INFO(this->get_logger(), "wireInsertionService: planning to target pose");

  // transform it into base_link so MoveIt can plan to it
  std::vector<geometry_msgs::msg::PoseStamped> pose_in_base_link_v;
  for(const auto & subPath : request->target_pose){

    geometry_msgs::msg::PoseStamped pose_in_base_link; 
    tf2::doTransform(subPath, pose_in_base_link, transformCabinetFrame);
    pose_in_base_link_v.push_back(pose_in_base_link);
  }
  
  std::vector<moveit_msgs::msg::RobotTrajectory> trajectories =  wireRoutingServiceMTC(pose_in_base_link_v);

  if (trajectories.empty()){
    response->success = false;
    response->trajectories = trajectories;
    response->message = "Wire Routing MTC task incompleted";
  }else{
    response->success = true;
    response->trajectories = trajectories;
    response->message = "Wire Routing MTC task completed";
  }
}

std::vector<moveit_msgs::msg::RobotTrajectory> WiringServer::wireRoutingServiceMTC(const std::vector<geometry_msgs::msg::PoseStamped> & target_poses)

{

  RCLCPP_INFO(this->get_logger(), "wireRoutingService called");
  
  namespace mtc = moveit::task_constructor;
  mtc::Task task;
  std::vector<moveit_msgs::msg::RobotTrajectory> trajectories; 
  task.stages()->setName("wire_wiring");
  task.setRobotModel(move_group_interface->getRobotModel());
  // Set task properties
  task.setProperty("group", arm_group_name);
  task.setProperty("ik_frame", tool_frame);

  if (target_poses.size() < 2) {
      RCLCPP_ERROR(this->get_logger(), "Need at least 2 poses for routing");
      return {};

  }


  // Stage 1: capture current robot state
  auto stage_state_current = std::make_unique<mtc::stages::CurrentState>("current state");
  // mtc::Stage* current_state_ptr = nullptr;
  // current_state_ptr = stage_state_current.get();
  task.add(std::move(stage_state_current));

  // Stage 2: Approach the source wire duct first
  {
    auto stage = std::make_unique<mtc::stages::MoveTo>("wiring", pipeline_planner);
    stage->setGroup(arm_group_name);

    // geometry_msgs::msg::PoseStamped current_pose = move_group_interface->getCurrentPose();
    // // Fix Z-Position
    // moveit_msgs::msg::OrientationConstraint ocm;

    // ocm.header.frame_id = "base_link";
    // ocm.link_name = tool_frame;
    // ocm.orientation = current_pose.pose.orientation;
    // ocm.absolute_x_axis_tolerance = M_PI;
    // ocm.absolute_y_axis_tolerance = M_PI;
    // ocm.absolute_z_axis_tolerance = 0.1;
    // ocm.weight = 1.0;

    // moveit_msgs::msg::Constraints path_constraints;
    // path_constraints.orientation_constraints.emplace_back(ocm);
    // stage->setPathConstraints(path_constraints);

    stage->setIKFrame(tool_frame);
    stage->setGoal(target_poses[0]);
    task.add(std::move(stage));

  }
  // Stage 3: Move along sub paths
  for (size_t i = 1; i < target_poses.size() - 1; i++){
      auto stage = std::make_unique<mtc::stages::MoveTo>("wiring", cartesian_planner);
      stage->setGroup(arm_group_name);
      stage->setIKFrame(tool_frame);
      stage->setGoal(target_poses[i]);
      task.add(std::move(stage));
  }

  // Stage 4: Approach the goal wire duct 
  {
    auto stage = std::make_unique<mtc::stages::MoveTo>("wiring", pipeline_planner);
    stage->setGroup(arm_group_name);
    stage->setIKFrame(tool_frame);
    stage->setGoal(target_poses[target_poses.size() - 1]);
    task.add(std::move(stage));
  }

  try
  {
    task.init();
  }
  catch (mtc::InitStageException& e)
  {
    RCLCPP_ERROR(this->get_logger(), "MTC planning Error");
    return {};

  }

  // 3. Plan
  if (!task.plan(5)) {
    RCLCPP_ERROR(this->get_logger(), "MTC planning failed");
    return {};

  }

  // 4. Execute
  const auto  solution = task.solutions().front();
  auto& introspection = task.introspection();
  RCLCPP_INFO(this->get_logger(), "MTC plan succeeded — executing");
  task.execute(*solution);
  introspection.publishSolution(*solution); // Broadcast the best solution
  
  moveit_task_constructor_msgs::msg::Solution solution_msg;
  solution->toMsg(solution_msg, &introspection);

  for (const auto& sub_traj : solution_msg.sub_trajectory) {
    const moveit_msgs::msg::RobotTrajectory& traj = sub_traj.trajectory;
    RCLCPP_INFO(get_logger(), "stage %u: %zu points",
                sub_traj.info.stage_id, traj.joint_trajectory.points.size());
    trajectories.push_back(sub_traj.trajectory);
  }
  return trajectories;
}

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);

  rclcpp::NodeOptions options;
  options.automatically_declare_parameters_from_overrides(true); 
  std::shared_ptr<WiringServer> node = std::make_shared<WiringServer>(options);
  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(node);
  std::thread spin_thread([&executor]() { executor.spin(); });

  node->init();

  spin_thread.join();
  rclcpp::shutdown();
  return 0;
}