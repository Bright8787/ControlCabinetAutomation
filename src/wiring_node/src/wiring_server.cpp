#include "wiring_node/wiring_server.hpp"
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <chrono>
#include <thread>

WiringServer::WiringServer(const rclcpp::NodeOptions & options)
: Node("wiring_server", options)
{
  wire_insertion_service_ = this->create_service<wiring_node::srv::PlanPath>(
    "wire_insertion",
    std::bind(&WiringServer::wireInsertionService, this,
      std::placeholders::_1, std::placeholders::_2));

  wire_routing_service_ = this->create_service<std_srvs::srv::SetBool>(
    "wire_routing",
    std::bind(&WiringServer::wireRoutingService, this,
      std::placeholders::_1, std::placeholders::_2));

  display_traj_pub_ = this->create_publisher<moveit_msgs::msg::DisplayTrajectory>(
    "/display_planned_path", 1);

  RCLCPP_INFO(this->get_logger(), "WiringServer ready.");
}

void WiringServer::init()
{
  move_group_interface = std::make_shared<moveit::planning_interface::MoveGroupInterface>(
    shared_from_this(), "gp8_arm");
  RCLCPP_INFO(this->get_logger(), "MoveGroupInterface initialised for group: gp8_arm");
}

bool WiringServer::planCartesianPath(
  const geometry_msgs::msg::PoseStamped & target_pose,
  moveit::planning_interface::MoveGroupInterface::Plan & plan)
{
  std::vector<geometry_msgs::msg::Pose> waypoints;
  waypoints.push_back(move_group_interface->getCurrentPose().pose);
  waypoints.push_back(target_pose.pose);

  geometry_msgs::msg::Pose current = move_group_interface->getCurrentPose().pose;
  waypoints.push_back(current);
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
  const std::shared_ptr<wiring_node::srv::PlanPath::Request> request,
  std::shared_ptr<wiring_node::srv::PlanPath::Response> response)
{
  RCLCPP_INFO(this->get_logger(), "wireInsertionService: planning to target pose");

  // // Approach the target
  // geometry_msgs::msg::PoseStamped target_pose = request->target_pose;
  // target_pose.pose.position.z +=  0.05;                   // Change later depends on the connection point pattern 
  // target_pose.pose.orientation.x = 1.0;
  // target_pose.pose.orientation.y = 0.0;
  // target_pose.pose.orientation.z = 0.0;
  // target_pose.pose.orientation.w = 0.0;
  // move_group_interface->setPoseTarget(target_pose, "tool0");

  // move_group_interface->setMaxVelocityScalingFactor(0.5);
  // move_group_interface->setMaxAccelerationScalingFactor(0.5);

  // moveit::planning_interface::MoveGroupInterface::Plan plan;
  // bool success = planPath(plan);
  // response->success = success;
  // response->trajectory = plan.trajectory_;
  // response->message = success ? "Wire insertion path planned successfully"
  //                              : "Planning failed — check pose reachability and constraints";
  // executePath(plan);

  // rclcpp::sleep_for(std::chrono::milliseconds(1000));

  // target_pose.pose.position.z = request->target_pose.pose.position.z;
  // move_group_interface->setPoseTarget(target_pose, "tool0"); // Change Velocity later
  // move_group_interface->setMaxVelocityScalingFactor(0.05);
  // move_group_interface->setMaxAccelerationScalingFactor(0.05);

  // success = planCartesianPath(target_pose, plan);
  // response->success = success;
  // response->trajectory = plan.trajectory_;
  // response->message = success ? "Wire insertion path planned successfully"
  //                              : "Planning failed — check pose reachability and constraints";
  // executePath(plan);
  wireInsertionMTC(request->target_pose);
  response->success = true;
  response->message = "Wire insertion MTC task completed";

}

void WiringServer::wireInsertionMTC(const geometry_msgs::msg::PoseStamped & target_pose)
{
  namespace mtc = moveit::task_constructor;
  mtc::Task task;
  task.stages()->setName("wire_insertion");
  task.loadRobotModel(shared_from_this());


  const auto& arm_group_name = "gp8_arm";
  const auto& tool_frame = "link_6_t";  // actual tip link from the URDF
  // Set task properties
  task.setProperty("group", arm_group_name);
  task.setProperty("ik_frame", tool_frame);

  // Planner for free-space approach: OMPL
  auto pipeline_planner = std::make_shared<mtc::solvers::PipelinePlanner>(shared_from_this(), "ompl");
  pipeline_planner->setMaxVelocityScalingFactor(0.3);
  pipeline_planner->setMaxAccelerationScalingFactor(0.3);

  // Planner for straight-line insertion: Cartesian
  auto cartesian_planner = std::make_shared<mtc::solvers::CartesianPath>();
  cartesian_planner->setMaxVelocityScalingFactor(0.05);
  cartesian_planner->setMaxAccelerationScalingFactor(0.05);
  cartesian_planner->setStepSize(0.01); // 1cm steps

  // Stage 1: capture current robot state
  auto stage_state_current = std::make_unique<mtc::stages::CurrentState>("current state");
  mtc::Stage* current_state_ptr = nullptr;
  current_state_ptr = stage_state_current.get();
  task.add(std::move(stage_state_current));


  // Stage 2: move to approach pose (5cm above target, tool pointing down)
  {
    auto stage = std::make_unique<mtc::stages::MoveTo>("approach", pipeline_planner);
    stage->setGroup(arm_group_name);

    geometry_msgs::msg::PoseStamped approach_pose = target_pose;
    approach_pose.pose.position.z += 0.05; // 5cm above insertion point
    approach_pose.pose.orientation.x = 1.0; // tool pointing down
    approach_pose.pose.orientation.y = 0.0;
    approach_pose.pose.orientation.z = 0.0;
    approach_pose.pose.orientation.w = 0.0;

    stage->setIKFrame(tool_frame);
    stage->setGoal(approach_pose);
    task.add(std::move(stage));
  }

  // // Stage 3: move straight down 5cm for insertion (Cartesian, world -Z)
  // {
  //   auto stage = std::make_unique<mtc::stages::MoveRelative>("insert", cartesian_planner);
  //   stage->setGroup("gp8_arm");
  //   stage->setIKFrame("tool0");

  //   geometry_msgs::msg::Vector3Stamped direction;
  //   direction.header.frame_id = "base_link";
  //   direction.vector.z = -0.05;

  //   stage->setDirection(direction);
  //   task.add(std::move(stage));
  // }

  // // Stage 4: retract straight back up
  // {
  //   auto stage = std::make_unique<mtc::stages::MoveRelative>("retract", cartesian_planner);
  //   stage->setGroup("gp8_arm");
  //   stage->setIKFrame("tool0");

  //   geometry_msgs::msg::Vector3Stamped direction;
  //   direction.header.frame_id = "base_link";
  //   direction.vector.z = 0.05;

  //   stage->setDirection(direction);
  //   task.add(std::move(stage));
  // }

  // Plan — solutions are sent to RViz automatically for preview
  try
  {
    task.init();
  }
  catch (mtc::InitStageException& e)
  {
    RCLCPP_ERROR(this->get_logger(), "MTC planning Error");
    return;
  }

  // 3. Plan
  if (!task.plan(5)) {
    RCLCPP_ERROR(this->get_logger(), "MTC planning failed");
    return;
  }

  // 4. Execute
  RCLCPP_INFO(this->get_logger(), "MTC plan succeeded — executing");
  
  task.execute(*task.solutions().front());
}

void WiringServer::wireRoutingService(
  const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
  std::shared_ptr<std_srvs::srv::SetBool::Response> response)
{
  RCLCPP_INFO(this->get_logger(), "wireRoutingService called with data=%d", request->data);

  // TODO: implement wire routing logic here

  response->success = true;
  response->message = "Wire routing handled successfully";
}

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);

  rclcpp::NodeOptions options;
  options.automatically_declare_parameters_from_overrides(true); //Not having this caused my planner to give zero time to all trajectory points - so cartesian planners work but OMPL plannners do not.
  std::shared_ptr<WiringServer> node = std::make_shared<WiringServer>(options);
  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(node);
  std::thread spin_thread([&executor]() { executor.spin(); });

  node->init();

  spin_thread.join();
  rclcpp::shutdown();
  return 0;
}