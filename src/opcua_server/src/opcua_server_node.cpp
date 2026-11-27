#include "opcua_server/opcua_server_node.hpp"
#include "wiring_node/job_exporter.hpp"
#include <chrono>
#include <thread>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2/LinearMath/Matrix3x3.h>
#include <cmath>

using namespace std::chrono_literals;

OpcuaServer::OpcuaServer(const rclcpp::NodeOptions &options)
    : Node("opcua_server", options)
{
  addWiringServerClients();
  RCLCPP_INFO(this->get_logger(), "Opcua Server ready");
}

/*******************************Set up ROS2 Services*******************************/
void OpcuaServer::addWiringServerClients()
{
  wireInsert_client = this->create_client<wiring_node::srv::WireInsert>("wire_insertion");
  planPath_client = this->create_client<wiring_node::srv::PlanPath>("wire_routing");
  meshToPath_client = this->create_client<wiring_node::srv::MeshToPath>("mesh_to_path");
}

bool OpcuaServer::callMeshToPathService(const std::string &mesh_name, std::vector<geometry_msgs::msg::PoseStamped> &return_path){

  auto request = std::make_shared<wiring_node::srv::MeshToPath::Request>();
  request->stl_file = mesh_name;

  while (!meshToPath_client->wait_for_service(1s))
  {
    if (!rclcpp::ok())
    {
      RCLCPP_ERROR(this->get_logger(), "Interrupted while waiting for mesh_to_path service.");
      return false;
    }
    RCLCPP_INFO(this->get_logger(), "mesh_to_path service not available, waiting...");
  }

  auto future = meshToPath_client->async_send_request(request);
  auto response = future.get();

  {
    return_path = response->path;
  }

  if (!response->success)
  {
    RCLCPP_WARN(this->get_logger(), "mesh_to_path service returned failure: %s",
                response->message.c_str());
  }
  return response->success;
}

bool OpcuaServer::callWireInsertionService(const std::vector<geometry_msgs::msg::PoseStamped> &target_pose, const bool is_start)
{

  auto request = std::make_shared<wiring_node::srv::WireInsert::Request>();
  request->target_pose = target_pose;
  request->is_start = is_start;

  while (!wireInsert_client->wait_for_service(1s))
  {
    if (!rclcpp::ok())
    {
      RCLCPP_ERROR(this->get_logger(), "Interrupted while waiting for wire_insertion service.");
      return false;
    }
    RCLCPP_INFO(this->get_logger(), "wire_insertion service not available, waiting...");
  }
  auto future = wireInsert_client->async_send_request(request);
  // Safe to block here: this callback runs on the OPC UA server's own thread
  // (main thread, via UA_Server_runUntilInterrupt), while the ROS executor
  // spins this node on a separate thread and will fulfill this future.
  auto response = future.get();
  {
    std::scoped_lock lock(cache_mutex_wirePreInsertion_pose_solution,
                          cache_mutex_wirePostInsertion_pose_solution,
                          cache_mutex_wirePreInsertion_solution,
                          cache_mutex_wirePostInsertion_solution,
                          cache_mutex_wirePreInsertion_planned_path_solution,
                          cache_mutex_wirePostInsertion_planned_path_solution
                          );
    if(is_start){
      wirePreInsertion_solution = response->solution;
      wirePreInsertion_pose_solution = response->stage_pose_solution;
      wirePreInsertion_planned_path_solution = response->planned_path_solution;
    }else{
      wirePostInsertion_solution = response->solution;
      wirePostInsertion_pose_solution = response->stage_pose_solution;
      wirePostInsertion_planned_path_solution = response->planned_path_solution; 
    }
  }

  updateWireInsertionStageIDsArray(is_start);

  if (!response->success)
  {
    RCLCPP_WARN(this->get_logger(), "wire_insertion service returned failure: %s",
                response->message.c_str());
  }

  return response->success;
}

bool OpcuaServer::callWireRoutingService(const std::vector<geometry_msgs::msg::PoseStamped> &target_poses)
{

  auto request = std::make_shared<wiring_node::srv::PlanPath::Request>();
  request->target_pose = target_poses;

  while (!planPath_client->wait_for_service(1s))
  {
    if (!rclcpp::ok())
    {
      RCLCPP_ERROR(this->get_logger(), "Interrupted while waiting for wire_routing service.");
      return false;
    }
    RCLCPP_INFO(this->get_logger(), "wire_routing service not available, waiting...");
  }

  auto future = planPath_client->async_send_request(request);
  auto response = future.get();

  {

    std::scoped_lock lock(cache_mutex_wireRouting_pose_solution,
                          cache_mutex_wireRouting_solution,
                          cache_mutex_wireRouting_planned_path_solution);

    wireRouting_solution = response->solution;
    wireRouting_pose_solution = response->stage_pose_solution;
    wireRouting_planned_path_solution = response->planned_path_solution;
  }

  if (!response->success)
  {
    RCLCPP_WARN(this->get_logger(), "wire_routing service returned failure: %s",
                response->message.c_str());
  }

  return response->success;
}

void OpcuaServer::updateWireInsertionStageIDsArray(const bool is_start)
{
  std::lock_guard<std::mutex> lock_pre(cache_mutex_wirePreInsertion_solution);
  std::lock_guard<std::mutex> lock_post(cache_mutex_wirePostInsertion_solution);

  wireInsertionStageIDsArray.clear();
  if(is_start){
    for (const auto &sub_traj : wirePreInsertion_solution.sub_trajectory)
    {
      RCLCPP_INFO(this->get_logger(), "Pre Insertion: stage %u: %zu points",
      sub_traj.info.stage_id, sub_traj.trajectory.joint_trajectory.points.size());
      wireInsertionStageIDsArray.push_back(sub_traj.info.stage_id);
    }
  }else{
    for (const auto &sub_traj : wirePostInsertion_solution.sub_trajectory)
    {
      RCLCPP_INFO(this->get_logger(), "Post Insertion: stage %u: %zu points",
      sub_traj.info.stage_id, sub_traj.trajectory.joint_trajectory.points.size());
      wireInsertionStageIDsArray.push_back(sub_traj.info.stage_id);
    }
  }
}
void OpcuaServer::updateWireRoutingStageIDsArray()
{
  std::lock_guard<std::mutex> lock(cache_mutex_wireRouting_solution);
  wireRoutingStageIDsArray.clear();
  for (const auto &sub_traj : wireRouting_solution.sub_trajectory)
  {
    RCLCPP_INFO(this->get_logger(), "Wire Routing stage %u: %zu points",
                sub_traj.info.stage_id, sub_traj.trajectory.joint_trajectory.points.size());
    wireRoutingStageIDsArray.push_back(sub_traj.info.stage_id);
  }
}
/*******************************Wiring trigger method*******************************/
UA_StatusCode OpcuaServer::wiringMethodCallback(
    UA_Server *server, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t, const UA_Variant *input,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);

  if (!UA_Variant_hasScalarType(&input[0], &UA_TYPES[UA_TYPES_STRING]))
    return UA_STATUSCODE_BADTYPEMISMATCH;
  const auto *ua_str = static_cast<const UA_String *>(input[0].data);
  std::string stl_file(reinterpret_cast<const char *>(ua_str->data), ua_str->length);

  // Long work in a worker thread; the server loop keeps running
    std::thread([self, server, output, stl_file]() {
      
    std::vector<geometry_msgs::msg::PoseStamped> path;
    bool ok = self->callMeshToPathService(stl_file, path) &&
              self->callWireInsertionService(path, true) &&
              self->callWireRoutingService(path) 
              && self->callWireInsertionService(path, false);
    {
      std::lock_guard<std::mutex> lock(async_mutex_);
      if (cancelled_ops_.erase(output))        // client gave up -> output memory is gone
        return;
      UA_String ret = ok ? UA_STRING_ALLOC("Update wiring StageID and Trajectory Success")
                         : UA_STRING_ALLOC("Update wiring StageID and Trajectory Failed");
      UA_Variant_setScalarCopy(output, &ret, &UA_TYPES[UA_TYPES_STRING]);
      UA_String_clear(&ret);
    }

    UA_Server_setAsyncCallMethodResult(server, output, UA_STATUSCODE_GOOD);   // send the response
  }).detach();

  return UA_STATUSCODE_GOODCOMPLETESASYNCHRONOUSLY;
}

void OpcuaServer::addWiringMethod(UA_Server *server)
{
  UA_Argument inputArgument;
  UA_Argument_init(&inputArgument);
  inputArgument.description = UA_LOCALIZEDTEXT("en-US", "STL file name in the meshes folder, e.g. Route1.stl");
  inputArgument.name = UA_STRING("StlFile");
  inputArgument.dataType = UA_TYPES[UA_TYPES_STRING].typeId;
  inputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_Argument outputArgument;
  UA_Argument_init(&outputArgument);
  outputArgument.description = UA_LOCALIZEDTEXT("en-US", "A String");
  outputArgument.name = UA_STRING("Status");
  outputArgument.dataType = UA_TYPES[UA_TYPES_STRING].typeId;
  outputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_MethodAttributes WiringAttr = UA_MethodAttributes_default;
  WiringAttr.description = UA_LOCALIZEDTEXT("en-US", "Plan+Execute wiring process, cache StageIds and Trajectory");
  WiringAttr.displayName = UA_LOCALIZEDTEXT("en-US", "Wiring");
  WiringAttr.executable = true;
  WiringAttr.userExecutable = true;
  UA_Server_addMethodNode(server, UA_NODEID_STRING(1, "Wiring"),
                            UA_NS0ID(OBJECTSFOLDER),
                            UA_NS0ID(HASCOMPONENT),
                            UA_QUALIFIEDNAME(1, "Wiring"),
                            WiringAttr, &wiringMethodCallback,
                            1, &inputArgument, 1, &outputArgument,     // <- 1 input now
                            /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addWiringMethod called");
}

/*******************************WireInsertion trigger method*******************************/
UA_StatusCode OpcuaServer::wireInsertionMethodCallback(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t, const UA_Variant *input,
    size_t, UA_Variant *output)
{

  auto *self = static_cast<OpcuaServer *>(methodContext);

  if (!UA_Variant_hasScalarType(&input[0], &UA_TYPES[UA_TYPES_STRING]))
    return UA_STATUSCODE_BADTYPEMISMATCH;

  const auto *ua_str = static_cast<const UA_String *>(input[0].data);
  std::string stl_file(reinterpret_cast<const char *>(ua_str->data), ua_str->length);  // UA_String is NOT null-terminated

  std::vector<geometry_msgs::msg::PoseStamped> path;
  bool ok = self->callMeshToPathService(stl_file, path) &&
            self->callWireInsertionService(path, true);

  UA_String ret = ok
                      ? UA_STRING_ALLOC("Update wireInsertion StageID and Trajectory Success")
                      : UA_STRING_ALLOC("Update wireInsertion StageID and Trajectory Failed");

  UA_Variant_setScalarCopy(output, &ret, &UA_TYPES[UA_TYPES_STRING]);
  UA_String_clear(&ret);
  UA_LOG_INFO(UA_Log_Stdout, UA_LOGCATEGORY_SERVER, "WireInsertion method was called");

  return UA_STATUSCODE_GOOD;
}

void OpcuaServer::addWireInsertionMethod(UA_Server *server)
{
  UA_Argument inputArgument;
  UA_Argument_init(&inputArgument);
  inputArgument.description = UA_LOCALIZEDTEXT("en-US", "STL file name in the meshes folder, e.g. Route1.stl");
  inputArgument.name = UA_STRING("StlFile");
  inputArgument.dataType = UA_TYPES[UA_TYPES_STRING].typeId;
  inputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_Argument outputArgument;
  UA_Argument_init(&outputArgument);
  outputArgument.description = UA_LOCALIZEDTEXT("en-US", "A String");
  outputArgument.name = UA_STRING("Status");
  outputArgument.dataType = UA_TYPES[UA_TYPES_STRING].typeId;
  outputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_MethodAttributes wireInsertionAttr = UA_MethodAttributes_default;
  wireInsertionAttr.description = UA_LOCALIZEDTEXT("en-US", "Plan+execute wire insertion, cache StageIds and Trajectory");
  wireInsertionAttr.displayName = UA_LOCALIZEDTEXT("en-US", "WireInsertion");
  wireInsertionAttr.executable = true;
  wireInsertionAttr.userExecutable = true;

  UA_Server_addMethodNode(server, UA_NODEID_STRING(1, "WireInsertion"),
                          UA_NS0ID(OBJECTSFOLDER),
                          UA_NS0ID(HASCOMPONENT),
                          UA_QUALIFIEDNAME(1, "WireInsertion"),
                          wireInsertionAttr, &wireInsertionMethodCallback,
                          1, &inputArgument, 1, &outputArgument,
                          /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addWireInsertionMethod called");
}

/*******************************WireRouting trigger method*******************************/
// UA_StatusCode OpcuaServer::wireRoutingMethodCallback(
//     UA_Server *, const UA_NodeId *, void *,
//     const UA_NodeId *, void *methodContext,
//     const UA_NodeId *, void *,
//     size_t, const UA_Variant *input,
//     size_t, UA_Variant *output)
// {
//   auto *self = static_cast<OpcuaServer *>(methodContext);

//   if (!UA_Variant_hasScalarType(&input[0], &UA_TYPES[UA_TYPES_STRING]))
//     return UA_STATUSCODE_BADTYPEMISMATCH;

//   const auto *ua_str = static_cast<const UA_String *>(input[0].data);
//   std::string stl_file(reinterpret_cast<const char *>(ua_str->data), ua_str->length);  // UA_String is NOT null-terminated

//   std::vector<geometry_msgs::msg::PoseStamped> path;
//   bool ok = self->callMeshToPathService(stl_file, path) &&
//             self->callWireRoutingService(path);

//   UA_String ret = ok
//                       ? UA_STRING_ALLOC("Update wireRouting StageID and Trajectory Success")
//                       : UA_STRING_ALLOC("Update wireRouting StageID and Trajectory Failed");

//   UA_Variant_setScalarCopy(output, &ret, &UA_TYPES[UA_TYPES_STRING]);
//   UA_String_clear(&ret);
//   UA_LOG_INFO(UA_Log_Stdout, UA_LOGCATEGORY_SERVER, "WireRouting method was called");

//   return UA_STATUSCODE_GOOD;
// }

void OpcuaServer::onAsyncCancelled(UA_Server *, const void *out)
{
  std::lock_guard<std::mutex> lock(async_mutex_);
  cancelled_ops_.insert(out);
}

UA_StatusCode OpcuaServer::wireRoutingMethodCallback(
    UA_Server *server, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t, const UA_Variant *input,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);

  if (!UA_Variant_hasScalarType(&input[0], &UA_TYPES[UA_TYPES_STRING]))
    return UA_STATUSCODE_BADTYPEMISMATCH;
  const auto *ua_str = static_cast<const UA_String *>(input[0].data);
  std::string stl_file(reinterpret_cast<const char *>(ua_str->data), ua_str->length);

  // Long work in a worker thread; the server loop keeps running
  std::thread([self, server, output, stl_file]() {
    std::vector<geometry_msgs::msg::PoseStamped> path;
    bool ok = self->callMeshToPathService(stl_file, path) &&
              self->callWireRoutingService(path);
    {
      std::lock_guard<std::mutex> lock(async_mutex_);
      if (cancelled_ops_.erase(output))        // client gave up -> output memory is gone
        return;
      UA_String ret = ok ? UA_STRING_ALLOC("Update wireRouting StageID and Trajectory Success")
                         : UA_STRING_ALLOC("Update wireRouting StageID and Trajectory Failed");
      UA_Variant_setScalarCopy(output, &ret, &UA_TYPES[UA_TYPES_STRING]);
      UA_String_clear(&ret);
    }

    UA_Server_setAsyncCallMethodResult(server, output, UA_STATUSCODE_GOOD);   // send the response
  }).detach();

  return UA_STATUSCODE_GOODCOMPLETESASYNCHRONOUSLY;
}

void OpcuaServer::addWireRoutingMethod(UA_Server *server)
{
  UA_Argument inputArgument;
  UA_Argument_init(&inputArgument);
  inputArgument.description = UA_LOCALIZEDTEXT("en-US", "STL file name in the meshes folder, e.g. Route1.stl");
  inputArgument.name = UA_STRING("StlFile");
  inputArgument.dataType = UA_TYPES[UA_TYPES_STRING].typeId;
  inputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_Argument outputArgument;
  UA_Argument_init(&outputArgument);
  outputArgument.description = UA_LOCALIZEDTEXT("en-US", "A String");
  outputArgument.name = UA_STRING("Status");
  outputArgument.dataType = UA_TYPES[UA_TYPES_STRING].typeId;
  outputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_MethodAttributes wireRoutingAttr = UA_MethodAttributes_default;
  wireRoutingAttr.description = UA_LOCALIZEDTEXT("en-US", "Plan+execute wire routing, cache StageIds and Trajectory");
  wireRoutingAttr.displayName = UA_LOCALIZEDTEXT("en-US", "WireRouting");
  wireRoutingAttr.executable = true;
  wireRoutingAttr.userExecutable = true;
  UA_Server_addMethodNode(server, UA_NODEID_STRING(1, "WireRouting"),
                            UA_NS0ID(OBJECTSFOLDER),
                            UA_NS0ID(HASCOMPONENT),
                            UA_QUALIFIEDNAME(1, "WireRouting"),
                            wireRoutingAttr, &wireRoutingMethodCallback,
                            1, &inputArgument, 1, &outputArgument,     // <- 1 input now
                            /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addWireRoutingMethod called");
}

/*******************************StageIds live variable*******************************/
UA_StatusCode OpcuaServer::readCurrentWireInsertionStageIDsArray(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *nodeContext, UA_Boolean,
    const UA_NumericRange *, UA_DataValue *value)
{
  auto *self = static_cast<OpcuaServer *>(nodeContext);

  std::lock_guard<std::mutex> lock(self->cache_mutex_wirePreInsertion_solution);
  UA_StatusCode retval = UA_Variant_setArrayCopy(
      &value->value,
      self->wireInsertionStageIDsArray.data(),
      self->wireInsertionStageIDsArray.size(),
      &UA_TYPES[UA_TYPES_UINT32]);

  if (retval != UA_STATUSCODE_GOOD)
  {
    return retval;
  }

  value->hasValue = true;
  return UA_STATUSCODE_GOOD;
}

UA_StatusCode OpcuaServer::writeDummy(UA_Server *server,
                                                     const UA_NodeId *sessionId, void *sessionContext,
                                                     const UA_NodeId *nodeId, void *nodeContext,
                                                     const UA_NumericRange *range, const UA_DataValue *data)
{
  UA_LOG_INFO(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
              "Changing the system stageIDs is not implemented");
  return UA_STATUSCODE_BADINTERNALERROR;
}

void OpcuaServer::addWireInsertionStageIDsArray(UA_Server *server)
{
  UA_DataSource stageIdsDataSource;
  stageIdsDataSource.read = readCurrentWireInsertionStageIDsArray;
  stageIdsDataSource.write = writeDummy;

  UA_VariableAttributes attr = UA_VariableAttributes_default;
  attr.description = UA_LOCALIZEDTEXT("en-US", "current WireInsertionStageIds");
  attr.displayName = UA_LOCALIZEDTEXT("en-US", "WireInsertionStageIds");
  attr.dataType = UA_TYPES[UA_TYPES_UINT32].typeId;
  attr.valueRank = UA_VALUERANK_ONE_DIMENSION;
  // For ValueRank >= 1, open62541 requires arrayDimensionsSize == valueRank (BadTypeMismatch
  // otherwise) -- a single dimension of 0 means "unbounded/dynamic length", per OPC UA Part 3.
  UA_UInt32 stageIdsDimension = 0;
  attr.arrayDimensionsSize = 1;
  attr.arrayDimensions = &stageIdsDimension;
  attr.accessLevel = UA_ACCESSLEVELMASK_READ;

  UA_StatusCode status = UA_Server_addDataSourceVariableNode(server,
                                                             UA_NODEID_STRING(1, "WireInsertionStageIds"),
                                                             UA_NS0ID(OBJECTSFOLDER),
                                                             UA_NS0ID(ORGANIZES),
                                                             UA_QUALIFIEDNAME(1, "WireInsertionStageIds"),
                                                             UA_NS0ID(BASEDATAVARIABLETYPE),
                                                             attr, stageIdsDataSource, /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addWireInsertionStageIDsArray called");
  if (status != UA_STATUSCODE_GOOD)
  {
    RCLCPP_ERROR(this->get_logger(), "Failed to add WireInsertionStageIds node: %s", UA_StatusCode_name(status));
  }
}

UA_StatusCode OpcuaServer::readCurrentWireRoutingStageIDsArray(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *nodeContext, UA_Boolean,
    const UA_NumericRange *, UA_DataValue *value)
{
  auto *self = static_cast<OpcuaServer *>(nodeContext);

  std::lock_guard<std::mutex> lock(self->cache_mutex_wireRouting_solution);
  UA_StatusCode retval = UA_Variant_setArrayCopy(
      &value->value,
      self->wireRoutingStageIDsArray.data(),
      self->wireRoutingStageIDsArray.size(),
      &UA_TYPES[UA_TYPES_UINT32]);

  if (retval != UA_STATUSCODE_GOOD)
  {
    return retval;
  }

  value->hasValue = true;
  return UA_STATUSCODE_GOOD;
}

void OpcuaServer::addWireRoutingStageIDsArray(UA_Server *server)
{
  UA_DataSource stageIdsDataSource;
  stageIdsDataSource.read = readCurrentWireRoutingStageIDsArray;
  stageIdsDataSource.write = writeDummy;

  UA_VariableAttributes attr = UA_VariableAttributes_default;
  attr.description = UA_LOCALIZEDTEXT("en-US", "current WireRoutingStageIds");
  attr.displayName = UA_LOCALIZEDTEXT("en-US", "WireRoutingStageIds");
  attr.dataType = UA_TYPES[UA_TYPES_UINT32].typeId;
  attr.valueRank = UA_VALUERANK_ONE_DIMENSION;
  // For ValueRank >= 1, open62541 requires arrayDimensionsSize == valueRank (BadTypeMismatch
  // otherwise) -- a single dimension of 0 means "unbounded/dynamic length", per OPC UA Part 3.
  UA_UInt32 stageIdsDimension = 0;
  attr.arrayDimensionsSize = 1;
  attr.arrayDimensions = &stageIdsDimension;
  attr.accessLevel = UA_ACCESSLEVELMASK_READ;

  UA_StatusCode status = UA_Server_addDataSourceVariableNode(server,
                                                             UA_NODEID_STRING(1, "WireRoutingStageIds"),
                                                             UA_NS0ID(OBJECTSFOLDER),
                                                             UA_NS0ID(ORGANIZES),
                                                             UA_QUALIFIEDNAME(1, "WireRoutingStageIds"),
                                                             UA_NS0ID(BASEDATAVARIABLETYPE),
                                                             attr, stageIdsDataSource, /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addWireRoutingStageIDsArray called");
  if (status != UA_STATUSCODE_GOOD)
  {
    RCLCPP_ERROR(this->get_logger(), "Failed to add WireRoutingStageIDs node: %s", UA_StatusCode_name(status));
  }
}

static void flattenTrajectory(const trajectory_msgs::msg::JointTrajectoryPoint  &pose_trajectory, std::vector<UA_Float> &flat) {

      constexpr float RAD_TO_DEG = 180.0 / M_PI;
      if (pose_trajectory.positions.size() < 6) {
        return;
      }else{
        flat.push_back(pose_trajectory.positions[0] * RAD_TO_DEG);        // S
        flat.push_back(pose_trajectory.positions[1] * RAD_TO_DEG);        // L
        flat.push_back(pose_trajectory.positions[2] * RAD_TO_DEG);        // U
        flat.push_back(pose_trajectory.positions[3] * RAD_TO_DEG);        // R
        flat.push_back(pose_trajectory.positions[4] * RAD_TO_DEG);        // B
        flat.push_back(pose_trajectory.positions[5] * RAD_TO_DEG);        // T
      }
}

static void flattenPose(const geometry_msgs::msg::Pose &pose, std::vector<UA_Float> &flat) {

    constexpr float M_TO_MM   = 1000.0;
    constexpr float RAD_TO_DEG = 180.0 / M_PI;

    tf2::Quaternion q(pose.orientation.x, pose.orientation.y,
                      pose.orientation.z, pose.orientation.w);
    double roll, pitch, yaw;                       // fixed-axis X, Y, Z
    tf2::Matrix3x3(q).getRPY(roll, pitch, yaw);

    flat.push_back(static_cast<float>(pose.position.x * M_TO_MM));
    flat.push_back(static_cast<float>(pose.position.y * M_TO_MM));
    flat.push_back(static_cast<float>(pose.position.z * M_TO_MM));
    flat.push_back(static_cast<float>(roll  * RAD_TO_DEG));
    flat.push_back(static_cast<float>(pitch * RAD_TO_DEG));
    flat.push_back(static_cast<float>(yaw   * RAD_TO_DEG));

}

static UA_Float findDistanceBetweenPose(const geometry_msgs::msg::Pose &pose_start, const geometry_msgs::msg::Pose &pose_end) {

    constexpr float M_TO_MM = 1000.0;

    const double dx = pose_end.position.x - pose_start.position.x;
    const double dy = pose_end.position.y - pose_start.position.y;
    const double dz = pose_end.position.z - pose_start.position.z;

    return static_cast<UA_Float>(std::sqrt(dx * dx + dy * dy + dz * dz) * M_TO_MM);
}

/*******************************PoseTrajectory live variable*******************************/
UA_StatusCode OpcuaServer::readCurrentWireRoutingPoseArray(
      UA_Server *server, const UA_NodeId *sessionId, void *sessionContext,
      const UA_NodeId *nodeId, void *nodeContext, UA_Boolean includeSourceTimeStamp,
      const UA_NumericRange *range, UA_DataValue *value){

    auto *self = static_cast<OpcuaServer *>(nodeContext);

    std::lock_guard<std::mutex> lock_wireInsertion(self->cache_mutex_wireRouting_pose_solution);
    
    std::vector<UA_Float> flat;
    size_t total_point = 0;
    std::vector<wiring_node::msg::StagePoses> *pose_solutions = &self->wireRouting_pose_solution;

    for (const auto &sub_pose_solution : *pose_solutions)
    {
        total_point += sub_pose_solution.poses.size();
        for (const auto &pose : sub_pose_solution.poses)
        {
          flattenPose(pose, flat);
        }
    }

  UA_StatusCode retval = UA_Variant_setArrayCopy(
      &value->value,
      flat.data(),
      flat.size(),
      &UA_TYPES[UA_TYPES_FLOAT]);
      
    if (retval != UA_STATUSCODE_GOOD)
    {
      return retval;
    }

    value->hasValue = true;
    return UA_STATUSCODE_GOOD;
}
void OpcuaServer::addGetTrajectoryWireRoutingPoseArrayMethod(UA_Server *server){

  UA_DataSource poseTrajectoryDataSource;
  poseTrajectoryDataSource.read = readCurrentWireRoutingPoseArray;
  poseTrajectoryDataSource.write = writeDummy;

  UA_VariableAttributes attr = UA_VariableAttributes_default;
  attr.description = UA_LOCALIZEDTEXT("en-US", "current WireRoutingPoseTrajectory");
  attr.displayName = UA_LOCALIZEDTEXT("en-US", "WireRoutingPoseTrajectory");
  attr.dataType = UA_TYPES[UA_TYPES_FLOAT].typeId;
  attr.valueRank = UA_VALUERANK_ONE_DIMENSION;

  // For ValueRank >= 1, open62541 requires arrayDimensionsSize == valueRank (BadTypeMismatch
  // otherwise) -- a single dimension of 0 means "unbounded/dynamic length", per OPC UA Part 3.

  UA_UInt32 poseTrajectoryDimension = 0;
  attr.arrayDimensionsSize = 1;
  attr.arrayDimensions = &poseTrajectoryDimension;
  attr.accessLevel = UA_ACCESSLEVELMASK_READ;

  UA_StatusCode status = UA_Server_addDataSourceVariableNode(server,
                                                             UA_NODEID_STRING(1, "WireRoutingPoseTrajectory"),
                                                             UA_NS0ID(OBJECTSFOLDER),
                                                             UA_NS0ID(ORGANIZES),
                                                             UA_QUALIFIEDNAME(1, "WireRoutingPoseTrajectory"),
                                                             UA_NS0ID(BASEDATAVARIABLETYPE),
                                                             attr, poseTrajectoryDataSource, /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addWireInsertionStageIDsArray called");
  if (status != UA_STATUSCODE_GOOD)
  {
    RCLCPP_ERROR(this->get_logger(), "Failed to add WireRoutingPoseTrajectory node: %s", UA_StatusCode_name(status));
  }

}

UA_StatusCode OpcuaServer::readCurrentWireInsertionPoseArray(
      UA_Server *server, const UA_NodeId *sessionId, void *sessionContext,
      const UA_NodeId *nodeId, void *nodeContext, UA_Boolean includeSourceTimeStamp,
      const UA_NumericRange *range, UA_DataValue *value){

    auto *self = static_cast<OpcuaServer *>(nodeContext);

    std::lock_guard<std::mutex> lock(self->cache_mutex_wirePreInsertion_pose_solution);
    
    std::vector<UA_Float> flat;
    size_t total_point = 0;
    std::vector<wiring_node::msg::StagePoses> *pose_solutions = &self->wirePreInsertion_pose_solution;

    for (const auto &sub_pose_solution : *pose_solutions)
    {
        total_point += sub_pose_solution.poses.size();
        for (const auto &pose : sub_pose_solution.poses)
        {
          flattenPose(pose, flat);
        }
    }

    UA_StatusCode retval = UA_Variant_setArrayCopy(
      &value->value,
      flat.data(),
      flat.size(),
      &UA_TYPES[UA_TYPES_FLOAT]);
      
    if (retval != UA_STATUSCODE_GOOD)
    {
      return retval;
    }

    value->hasValue = true;
    return UA_STATUSCODE_GOOD;
}

void OpcuaServer::addGetTrajectoryWireInsertionPoseArrayMethod(UA_Server *server){

  UA_DataSource poseTrajectoryDataSource;
  poseTrajectoryDataSource.read = readCurrentWireInsertionPoseArray;
  poseTrajectoryDataSource.write = writeDummy;

  UA_VariableAttributes attr = UA_VariableAttributes_default;
  attr.description = UA_LOCALIZEDTEXT("en-US", "current WireInsertionPoseTrajectory");
  attr.displayName = UA_LOCALIZEDTEXT("en-US", "WireInsertionPoseTrajectory");
  attr.dataType = UA_TYPES[UA_TYPES_FLOAT].typeId;
  attr.valueRank = UA_VALUERANK_ONE_DIMENSION;
  
  // For ValueRank >= 1, open62541 requires arrayDimensionsSize == valueRank (BadTypeMismatch
  // otherwise) -- a single dimension of 0 means "unbounded/dynamic length", per OPC UA Part 3.

  UA_UInt32 poseTrajectoryDimension = 0;
  attr.arrayDimensionsSize = 1;
  attr.arrayDimensions = &poseTrajectoryDimension;
  attr.accessLevel = UA_ACCESSLEVELMASK_READ;

  UA_StatusCode status = UA_Server_addDataSourceVariableNode(server,
                                                             UA_NODEID_STRING(1, "WireInsertionPoseTrajectory"),
                                                             UA_NS0ID(OBJECTSFOLDER),
                                                             UA_NS0ID(ORGANIZES),
                                                             UA_QUALIFIEDNAME(1, "WireInsertionPoseTrajectory"),
                                                             UA_NS0ID(BASEDATAVARIABLETYPE),
                                                             attr, poseTrajectoryDataSource, /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addWireInsertionStageIDsArray called");
  if (status != UA_STATUSCODE_GOOD)
  {
    RCLCPP_ERROR(this->get_logger(), "Failed to add WireInsertionPoseTrajectory node: %s", UA_StatusCode_name(status));
  }
  
}
/*******************************GetTrajectoryPositions(stage_id)*******************************/
UA_StatusCode OpcuaServer::getTrajectoryPoseWireInsertionStageIDMethodCallback(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t, const UA_Variant *input,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);
  UA_UInt32 requested_stage_id = *static_cast<UA_UInt32 *>(input[0].data);

  std::lock_guard<std::mutex> lock(self->cache_mutex_wirePreInsertion_pose_solution);

  for (const auto &sub_pose_solution : self->wirePreInsertion_pose_solution)
  {

    if (sub_pose_solution.stage_id != requested_stage_id)
    {
      continue;
    }

    std::vector<UA_Float> flat;
    flat.reserve(sub_pose_solution.poses.size() * 7); // Pose: 3 Orientation: 4

    for (const auto &pose : sub_pose_solution.poses)
    {
      flattenPose(pose, flat);
    }

    UA_StatusCode retval = UA_Variant_setArrayCopy(
        output, flat.data(), flat.size(), &UA_TYPES[UA_TYPES_FLOAT]);
    if (retval != UA_STATUSCODE_GOOD)
    {
      return retval;
    }

    UA_UInt32 *dims = static_cast<UA_UInt32 *>(UA_Array_new(2, &UA_TYPES[UA_TYPES_UINT32]));
    dims[0] = static_cast<UA_UInt32>(sub_pose_solution.poses.size());  // rows = poses in this stage
    dims[1] = 7;                                                                    // cols = x,y,z,qx,qy,qz,qw
    output->arrayDimensions = dims;
    output->arrayDimensionsSize = 2;

    return UA_STATUSCODE_GOOD; 
  }

  return UA_STATUSCODE_BADINVALIDARGUMENT; // unknown stage_id
}

void OpcuaServer::addGetTrajectoryPoseWireInsertionStageIDMethod(UA_Server *server)
{

  UA_Argument inputArgument;
  UA_Argument_init(&inputArgument);
  inputArgument.description = UA_LOCALIZEDTEXT("en-US", "stage id (from StageIds)");
  inputArgument.name = UA_STRING("stage_id");
  inputArgument.dataType = UA_TYPES[UA_TYPES_UINT32].typeId;
  inputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_Argument outputArgument;
  UA_Argument_init(&outputArgument);
  outputArgument.description = UA_LOCALIZEDTEXT("en-US", "Pose Trajectory");
  outputArgument.name = UA_STRING("PoseTrajectory");
  outputArgument.dataType = UA_TYPES[UA_TYPES_FLOAT].typeId;
  outputArgument.valueRank = UA_VALUERANK_TWO_DIMENSIONS;

  UA_MethodAttributes attr = UA_MethodAttributes_default;
  attr.description = UA_LOCALIZEDTEXT("en-US", "GetWireInsertionTrajectoryPoseStageID");
  attr.displayName = UA_LOCALIZEDTEXT("en-US", "GetWireInsertionTrajectoryPoseStageID");
  attr.executable = true;
  attr.userExecutable = true;

  UA_Server_addMethodNode(server, UA_NODEID_STRING(1, "GetWireInsertionTrajectoryPoseStageID"),
                          UA_NS0ID(OBJECTSFOLDER),
                          UA_NS0ID(HASCOMPONENT),
                          UA_QUALIFIEDNAME(1, "GetWireInsertionTrajectoryPoseStageID"),
                          attr, &getTrajectoryPoseWireInsertionStageIDMethodCallback,
                          1, &inputArgument, 1, &outputArgument,
                          /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addGetTrajectoryPoseWireInsertionMethod called");
}

UA_StatusCode OpcuaServer::getTrajectoryPoseWireRoutingStageIDMethodCallback(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t, const UA_Variant *input,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);
  UA_UInt32 requested_stage_id = *static_cast<UA_UInt32 *>(input[0].data);

  std::lock_guard<std::mutex> lock(self->cache_mutex_wireRouting_solution);
  for (const auto &sub_pose_solution : self->wireRouting_pose_solution)
  {

    if (sub_pose_solution.stage_id != requested_stage_id)
    {
      continue;
    }

    std::vector<UA_Float> flat;
    flat.reserve(sub_pose_solution.poses.size() * 7); // Pose: 3 Orientation: 4

    for (const auto &pose : sub_pose_solution.poses)
    {
      flattenPose(pose, flat);
    }

    UA_StatusCode retval = UA_Variant_setArrayCopy(
        output, flat.data(), flat.size(), &UA_TYPES[UA_TYPES_FLOAT]);
    if (retval != UA_STATUSCODE_GOOD)
    {
      return retval;
    }

    UA_UInt32 *dims = static_cast<UA_UInt32 *>(UA_Array_new(2, &UA_TYPES[UA_TYPES_UINT32]));
    dims[0] = static_cast<UA_UInt32>(sub_pose_solution.poses.size());  // rows = poses in this stage
    dims[1] = 7;                                                                    // cols = x,y,z,qx,qy,qz,qw
    output->arrayDimensions = dims;
    output->arrayDimensionsSize = 2;

    return UA_STATUSCODE_GOOD; 
  }

  return UA_STATUSCODE_BADINVALIDARGUMENT; // unknown stage_id
}

void OpcuaServer::addGetTrajectoryPoseWireRoutingStageIDMethod(UA_Server *server)
{

  UA_Argument inputArgument;
  UA_Argument_init(&inputArgument);
  inputArgument.description = UA_LOCALIZEDTEXT("en-US", "stage id (from StageIds)");
  inputArgument.name = UA_STRING("stage_id");
  inputArgument.dataType = UA_TYPES[UA_TYPES_UINT32].typeId;
  inputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_Argument outputArgument;
  UA_Argument_init(&outputArgument);
  outputArgument.description = UA_LOCALIZEDTEXT("en-US", "Pose Trajectory");
  outputArgument.name = UA_STRING("PoseTrajectory");
  outputArgument.dataType = UA_TYPES[UA_TYPES_FLOAT].typeId;
  outputArgument.valueRank = UA_VALUERANK_TWO_DIMENSIONS;

  UA_MethodAttributes attr = UA_MethodAttributes_default;
  attr.description = UA_LOCALIZEDTEXT("en-US", "GetWireRoutingTrajectoryPoseStageID");
  attr.displayName = UA_LOCALIZEDTEXT("en-US", "GetWireRoutingTrajectoryPoseStageID");
  attr.executable = true;
  attr.userExecutable = true;

  UA_Server_addMethodNode(server, UA_NODEID_STRING(1, "GetWireRoutingTrajectoryPoseStageID"),
                          UA_NS0ID(OBJECTSFOLDER),
                          UA_NS0ID(HASCOMPONENT),
                          UA_QUALIFIEDNAME(1, "GetWireRoutingTrajectoryPoseStageID"),
                          attr, &getTrajectoryPoseWireRoutingStageIDMethodCallback,
                          1, &inputArgument, 1, &outputArgument,
                          /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addGetTrajectoryPoseWireRoutingMethod called");
}
/*******************************TransferTrajectoryPositions (pre-insertion + routing + post-insertion, no input needed)*******************************/
/*Transfer ROS Trajectory to the PLC Controller*/
UA_StatusCode OpcuaServer::transferTrajectoryMethodCallback(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t, const UA_Variant *,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);

  constexpr size_t VALS = 6;            // 6 = xyz + euler; must match flattenPose
  constexpr size_t CAPACITY = 1900;     // = PLC array length, multiple of VALS (170 poses)

  std::vector<int> wire_pre_insert_stages_array;
  wire_pre_insert_stages_array.reserve(20);
  int wire_pre_insert_total_stage = 0;

  std::vector<int> wire_routing_stages_array;
  wire_routing_stages_array.reserve(20);
  int wire_routing_total_stage = 0;

  std::vector<int> wire_post_insert_stages_array;
  wire_post_insert_stages_array.reserve(20);
  int wire_post_insert_total_stage = 0;

  size_t pre_insertion_total_points = 0;
  size_t routing_total_points = 0;
  size_t post_insertion_total_points = 0;

  std::vector<UA_Float> flat_pre_insertion;
  std::vector<UA_Float> flat_routing;
  std::vector<UA_Float> flat_post_insertion;

  std::vector<UA_Float> distance_between_pose_routing;

  const std::string path_pre = "/root/ros2_ws/ControlCabinetAutomation/temp/WIRE_PRE_INSERT.JBI";
  const std::string path_routing = "/root/ros2_ws/ControlCabinetAutomation/temp/WIRE_ROUTING.JBI";
  const std::string path_post = "/root/ros2_ws/ControlCabinetAutomation/temp/WIRE_POST_INSERT.JBI";

  // Prepare data block
  {
    std::scoped_lock lock(self->cache_mutex_wirePreInsertion_pose_solution,
                      self->cache_mutex_wirePostInsertion_pose_solution,
                      self->cache_mutex_wireRouting_pose_solution,
                      self->cache_mutex_wirePreInsertion_solution,
                      self->cache_mutex_wirePostInsertion_solution,
                      self->cache_mutex_wireRouting_solution);

    flat_pre_insertion.reserve(CAPACITY);
    flat_routing.reserve(CAPACITY);
    flat_post_insertion.reserve(CAPACITY);

    for (const auto &stage : self->wirePreInsertion_pose_solution) {
      if(stage.stage_id == 3) continue;
        pre_insertion_total_points += stage.poses.size();
      if(stage.poses.size() != 0){
          wire_pre_insert_total_stage += 1;
        wire_pre_insert_stages_array.push_back(stage.poses.size());
        printf("Pre-insertion: added %zu points, total_stage %d\n", stage.poses.size(), wire_pre_insert_total_stage );
      }
      for (const auto &pose : stage.poses){
            flattenPose(pose, flat_pre_insertion);
      }

      if(writeJbiFlatten(path_pre,"wirePreInsertion",flat_pre_insertion,4)){
        printf("JBI Exported\n");
      }else{
        printf("JBI Failed\n");
      }


    }

    bool have_prev_routing_pose = false;
    geometry_msgs::msg::Pose prev_routing_pose;

    routing_total_points = self->wireRouting_planned_path_solution.size();
    for (const auto &posestamped : self->wireRouting_planned_path_solution) {
            flattenPose(posestamped.pose, flat_routing);
    }

    printf("Routing: added %zu points\n", routing_total_points);
          
    // for (const auto &stage : self->wireRouting_pose_solution) {
    //   routing_total_points += stage.poses.size();
    //   if(stage.poses.size() != 0){
    //     wire_routing_total_stage += 1;
    //     wire_routing_stages_array.push_back(stage.poses.size());
    //     printf("Routing: added %zu points, total_stage %d\n", stage.poses.size(), wire_routing_total_stage );
    //   }
    //   for (const auto &pose : stage.poses){
    //         flattenPose(pose, flat_routing);
    //         if (have_prev_routing_pose) {
    //           distance_between_pose_routing.push_back(findDistanceBetweenPose(prev_routing_pose, pose));
    //         }
    //         prev_routing_pose = pose;
    //         have_prev_routing_pose = true;
    //   }
    // }

    if(writeJbiFlatten(path_routing,"wireRouting",flat_routing,4)){
        printf("JBI Exported\n");
      }else{
        printf("JBI Failed\n");
    }


    for (const auto &stage : self->wirePostInsertion_pose_solution) {
      post_insertion_total_points += stage.poses.size();
      if(stage.poses.size() != 0){
        wire_post_insert_total_stage += 1;
        wire_post_insert_stages_array.push_back(stage.poses.size());
        printf("Post-insertion: added %zu points, total_stage %d\n", stage.poses.size(), wire_post_insert_total_stage );
      }
      for (const auto &pose : stage.poses){
            flattenPose(pose, flat_post_insertion);
      }
    }

    if(writeJbiFlatten(path_post,"wirePostInsertion",flat_post_insertion,4)){
        printf("JBI Exported\n");
      }else{
        printf("JBI Failed\n");
    }

    const bool capacity_exceeded = (flat_pre_insertion.size() > CAPACITY)
                          || (flat_routing.size() > CAPACITY)
                          || (flat_post_insertion.size() > CAPACITY);

    if (capacity_exceeded) {
      printf("Capacity of transferable poses exceeded: pre=%zu routing=%zu post=%zu (max %zu)\n",
             flat_pre_insertion.size(), flat_routing.size(), flat_post_insertion.size(), CAPACITY);
      return UA_STATUSCODE_BADOUTOFRANGE;
    }

    // Fill empty spaces with 0
    wire_pre_insert_stages_array.resize(20, 0);
    wire_routing_stages_array.resize(20, 0);
    wire_post_insert_stages_array.resize(20, 0);
    flat_pre_insertion.resize(CAPACITY, 0.0f);
    flat_routing.resize(CAPACITY, 0.0f);
    flat_post_insertion.resize(CAPACITY, 0.0f);
  }

  // --- connect to PLC (always cleaned up, on every path)
  UA_Client *client = self->init_opcua_client();
  if (!client) {
    return UA_STATUSCODE_BADOUTOFMEMORY;
  }

  UA_StatusCode rc = UA_Client_connect(client, "opc.tcp://192.168.179.10:4840");
  if (rc != UA_STATUSCODE_GOOD) {
      UA_Client_disconnect(client);
      UA_Client_delete(client);
    return rc;
  }
  printf("Connection Successful \n");

  UA_UInt16 nsIf = 4;
  UA_String uri = UA_STRING_STATIC("http://PosTable_Transfer");
  if (UA_Client_NamespaceGetIndex(client, &uri, &nsIf) != UA_STATUSCODE_GOOD)
    printf("namespace lookup failed, using fallback ns=%u\n", nsIf);

  // TODO(verify in UAExpert): routing and post-insertion currently reuse the SAME
  // numeric node IDs as pre-insertion below. Until these are replaced with their
  // own distinct PLC node IDs, the three writes will overwrite each other on the
  // real PLC and only the last one (post-insertion) will stick.
  UA_NodeId target_pre_insertion = UA_NODEID_NUMERIC(nsIf, 3714);
  UA_NodeId target_routing       = UA_NODEID_NUMERIC(nsIf, 7536);
  UA_NodeId target_post_insertion = UA_NODEID_NUMERIC(nsIf, 5625);  
  
  UA_NodeId wire_pre_insert_pos_opcua_size_ = UA_NODEID_NUMERIC(nsIf, 1213);
  UA_NodeId wire_pre_insert_stages_        = UA_NODEID_NUMERIC(nsIf, 1215);
  UA_NodeId wire_pre_insert_total_stage_   = UA_NODEID_NUMERIC(nsIf, 1214);

  UA_NodeId wire_routing_pos_opcua_size_ = UA_NODEID_NUMERIC(nsIf, 3661);  
  UA_NodeId wire_routing_stages_        = UA_NODEID_NUMERIC(nsIf, 3672);   
  UA_NodeId wire_routing_total_stage_   = UA_NODEID_NUMERIC(nsIf, 3703);   

  UA_NodeId wire_post_insert_pos_opcua_size_ = UA_NODEID_NUMERIC(nsIf, 2437); 
  UA_NodeId wire_post_insert_stages_        = UA_NODEID_NUMERIC(nsIf, 2439); 
  UA_NodeId wire_post_insert_total_stage_   = UA_NODEID_NUMERIC(nsIf, 2438); 

  // Writes one trajectory's position array + its 3 metadata values, under the same client connection.
  auto writeTrajectoryBlock = [&](const char *label,
                                   const UA_NodeId &target, std::vector<UA_Float> &flat,
                                   const UA_NodeId &size_node, size_t total_points,
                                   const UA_NodeId &total_stage_node, int total_stage,
                                   const UA_NodeId &stages_node, std::vector<int> &stages_array) -> UA_StatusCode
  {
    UA_Variant w;
    UA_Variant_setArray(&w, flat.data(), flat.size(), &UA_TYPES[UA_TYPES_FLOAT]);
    UA_StatusCode rc_local = UA_Client_writeValueAttribute(client, target, &w);
    if (rc_local != UA_STATUSCODE_GOOD) {
      printf("%s: write data failed: %s\n", label, UA_StatusCode_name(rc_local));
      return rc_local;
    }
    printf("%s: trajectory data successfully written\n", label);

    UA_Int32 total_points_ = static_cast<UA_Int32>(total_points);
    UA_Variant vc;
    UA_Variant_setScalar(&vc, &total_points_, &UA_TYPES[UA_TYPES_INT32]);
    rc_local = UA_Client_writeValueAttribute(client, size_node, &vc);
    if (rc_local != UA_STATUSCODE_GOOD) {
      printf("%s: pos_opcua_size write failed: %s\n", label, UA_StatusCode_name(rc_local));
      return rc_local;
    }

    UA_Int32 total_stage_ = static_cast<UA_Int32>(total_stage);
    UA_Variant_setScalar(&vc, &total_stage_, &UA_TYPES[UA_TYPES_INT32]);
    rc_local = UA_Client_writeValueAttribute(client, total_stage_node, &vc);
    if (rc_local != UA_STATUSCODE_GOOD) {
      printf("%s: total_stage write failed: %s\n", label, UA_StatusCode_name(rc_local));
      return rc_local;
    }

    UA_Variant_setArray(&w, stages_array.data(), stages_array.size(), &UA_TYPES[UA_TYPES_INT32]);
    rc_local = UA_Client_writeValueAttribute(client, stages_node, &w);
    if (rc_local != UA_STATUSCODE_GOOD) {
      printf("%s: stages_array write failed: %s\n", label, UA_StatusCode_name(rc_local));
      return rc_local;
    }

    printf("%s: metadata successfully written\n", label);
    return UA_STATUSCODE_GOOD;
  };

  rc = writeTrajectoryBlock("pre_insertion", target_pre_insertion, flat_pre_insertion,
                             wire_pre_insert_pos_opcua_size_, pre_insertion_total_points,
                             wire_pre_insert_total_stage_, wire_pre_insert_total_stage,
                             wire_pre_insert_stages_, wire_pre_insert_stages_array);
  if (rc != UA_STATUSCODE_GOOD) { UA_Client_disconnect(client); UA_Client_delete(client); return rc; }

  rc = writeTrajectoryBlock("routing", target_routing, flat_routing,
                             wire_routing_pos_opcua_size_, routing_total_points,
                             wire_routing_total_stage_, wire_routing_total_stage,
                             wire_routing_stages_, wire_routing_stages_array);
  if (rc != UA_STATUSCODE_GOOD) { UA_Client_disconnect(client); UA_Client_delete(client); return rc; }

  rc = writeTrajectoryBlock("post_insertion", target_post_insertion, flat_post_insertion,
                             wire_post_insert_pos_opcua_size_, post_insertion_total_points,
                             wire_post_insert_total_stage_, wire_post_insert_total_stage,
                             wire_post_insert_stages_, wire_post_insert_stages_array);
  if (rc != UA_STATUSCODE_GOOD) { UA_Client_disconnect(client); UA_Client_delete(client); return rc; }

  UA_Client_disconnect(client);
  UA_Client_delete(client);

  UA_String ret = UA_STRING_ALLOC("Transfer Wiring Success");
  UA_Variant_setScalarCopy(output, &ret, &UA_TYPES[UA_TYPES_STRING]);
  UA_String_clear(&ret);

  return UA_STATUSCODE_GOOD;
}

void OpcuaServer::addTransferTrajectoryMethod(UA_Server *server)
{
  UA_Argument outputArgument;
  UA_Argument_init(&outputArgument);
  outputArgument.description = UA_LOCALIZEDTEXT("en-US", "Result");
  outputArgument.name = UA_STRING("Status");
  outputArgument.dataType = UA_TYPES[UA_TYPES_STRING].typeId;
  outputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_MethodAttributes attr = UA_MethodAttributes_default;
  attr.description = UA_LOCALIZEDTEXT("en-US", "TransferCurrentTrajectory");
  attr.displayName = UA_LOCALIZEDTEXT("en-US", "TransferCurrentTrajectory");
  attr.executable = true;
  attr.userExecutable = true;

  UA_Server_addMethodNode(server, UA_NODEID_STRING(1, "TransferCurrentTrajectory"),
                          UA_NS0ID(OBJECTSFOLDER),
                          UA_NS0ID(HASCOMPONENT),
                          UA_QUALIFIEDNAME(1, "TransferCurrentTrajectory"),
                          attr, &transferTrajectoryMethodCallback,
                          0, NULL, 1, &outputArgument,
                          /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addTransferCurrentWiringTrajectory called");
}

/*******************************Server init*******************************/
UA_Server *OpcuaServer::init_opcua_server()
{
  UA_Server *server = UA_Server_new();  
  // addWireInsertionMethod(server);
  addWireInsertionStageIDsArray(server);
  addWiringMethod(server);
  // addWireRoutingMethod(server);
  addWireRoutingStageIDsArray(server);
  addGetTrajectoryPoseWireInsertionStageIDMethod(server);
  addGetTrajectoryPoseWireRoutingStageIDMethod(server);
  addTransferTrajectoryMethod(server);
  addGetTrajectoryWireInsertionPoseArrayMethod(server);
  addGetTrajectoryWireRoutingPoseArrayMethod(server);
  return server;
}
/*******************************Client init*******************************/
UA_Client *OpcuaServer::init_opcua_client()
{
  UA_Client *client = UA_Client_new();
  UA_ClientConfig_setDefault(UA_Client_getConfig(client));
  return client;
}
/*******************************Node lifecycle*******************************/
UA_StatusCode OpcuaServer::init()
{
  UA_Server *server = init_opcua_server();

  /* Set the cancel callback */
  UA_ServerConfig *sc = UA_Server_getConfig(server);
  sc->asyncOperationTimeout = 10 * 60 * 1000.0;            // 10 min before the server cancels (0 = never)
  sc->asyncOperationCancelCallback = &OpcuaServer::onAsyncCancelled;

  UA_StatusCode status = UA_Server_runUntilInterrupt(server);
  UA_Server_delete(server);
  return status;
}

int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);

  rclcpp::NodeOptions options;
  options.automatically_declare_parameters_from_overrides(true);
  std::shared_ptr<OpcuaServer> node = std::make_shared<OpcuaServer>(options);
  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(node);
  std::thread spin_thread([&executor]()
                          { executor.spin(); });

  node->init();

  rclcpp::shutdown();
  spin_thread.join();
  return 0;
}