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

bool OpcuaServer::callWireInsertionService(const geometry_msgs::msg::PoseStamped &target_pose)
{

  auto request = std::make_shared<wiring_node::srv::WireInsert::Request>();
  request->target_pose = target_pose;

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
    std::lock_guard<std::mutex> lock_wireInsertion_solution(cache_mutex_wireInsertion_solution);
    std::lock_guard<std::mutex> lock_wireInsertion_pose_solution(cache_mutex_wireInsertion_pose_solution);
    wireInsertion_solution = response->solution;
    wireInsertion_pose_solution = response->stage_pose_solution;
  }

  updateWireInsertionStageIDsArray();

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
    std::lock_guard<std::mutex> lock_wireRouting_solution(cache_mutex_wireRouting_solution);
    std::lock_guard<std::mutex> lock_wireRouting_pose_solution(cache_mutex_wireRouting_pose_solution);

    wireRouting_solution = response->solution;
    wireRouting_pose_solution = response->stage_pose_solution;

  }

  if (!response->success)
  {
    RCLCPP_WARN(this->get_logger(), "wire_routing service returned failure: %s",
                response->message.c_str());
  }

  return response->success;
}

void OpcuaServer::updateWireInsertionStageIDsArray()
{
  std::lock_guard<std::mutex> lock(cache_mutex_wireInsertion_solution);
  wireInsertionStageIDsArray.clear();
  for (const auto &sub_traj : wireInsertion_solution.sub_trajectory)
  {
    RCLCPP_INFO(this->get_logger(), "stage %u: %zu points",
                sub_traj.info.stage_id, sub_traj.trajectory.joint_trajectory.points.size());
    wireInsertionStageIDsArray.push_back(sub_traj.info.stage_id);
  }
}
void OpcuaServer::updateWireRoutingStageIDsArray()
{
  std::lock_guard<std::mutex> lock(cache_mutex_wireRouting_solution);
  wireRoutingStageIDsArray.clear();
  for (const auto &sub_traj : wireRouting_solution.sub_trajectory)
  {
    RCLCPP_INFO(this->get_logger(), "stage %u: %zu points",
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
              self->callWireInsertionService(path.front()) &&
              self->callWireRoutingService(path) &&
              self->callWireInsertionService(path.back());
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
            self->callWireInsertionService(path.front());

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

  std::lock_guard<std::mutex> lock(self->cache_mutex_wireInsertion_solution);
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

    std::lock_guard<std::mutex> lock_wireInsertion(self->cache_mutex_wireInsertion_pose_solution);
    
    std::vector<UA_Float> flat;
    size_t total_point = 0;
    std::vector<wiring_node::msg::StagePoses> *pose_solutions = &self->wireInsertion_pose_solution;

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

  std::lock_guard<std::mutex> lock(self->cache_mutex_wireInsertion_pose_solution);

  for (const auto &sub_pose_solution : self->wireInsertion_pose_solution)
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
/*******************************GetTransferTrajectoryPositions(0: Wire Insertion 1: WireRouting)*******************************/
/*Transfer ROS Trajectory to the PLC Controller*/
UA_StatusCode OpcuaServer::transferTrajectoryMethodCallback(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t inputSize, const UA_Variant *input,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);
  printf("input type: %s, isScalar: %d\n",
        input[0].type ? input[0].type->typeName : "null",
        UA_Variant_isScalar(&input[0]));

  // --- input check
  if (inputSize < 1 || !UA_Variant_hasScalarType(&input[0], &UA_TYPES[UA_TYPES_INT32]))
    return UA_STATUSCODE_BADINVALIDARGUMENT;
  const UA_Int32 requested_transfer = *static_cast<UA_UInt32 *>(input[0].data);

  constexpr size_t VALS = 6;            // 7 = xyz + quaternion; must match flattenPose
  constexpr size_t CAPACITY = 1200;     // = PLC array length, multiple of VALS (170 poses)
  const std::string path = "/root/ros2_ws/ControlCabinetAutomation/temp/WIRE_INSERT.JBI";

  // --- copy data under the lock, then release it before any network I/O
  std::vector<UA_Float> flat;
  std::vector<int> wire_insert_stages_array;
  int wire_insert_total_stage = 0;

  flat.reserve(CAPACITY);
  wire_insert_stages_array.reserve(20);


  size_t total_points = 0;
  {
    std::scoped_lock lock(self->cache_mutex_wireInsertion_pose_solution,
                          self->cache_mutex_wireRouting_pose_solution, 
                          self->cache_mutex_wireInsertion_solution, 
                          self->cache_mutex_wireRouting_solution);


    switch (requested_transfer) {

      case WIREINSERTION: 

        for (const auto &sub : self->wireInsertion_solution.sub_trajectory){
            const trajectory_msgs::msg::JointTrajectory &joint_trajectory = sub.trajectory.joint_trajectory;
            if (joint_trajectory.joint_names.empty()){
              continue;
            }
            if(sub.info.stage_id == 3){
              const size_t n = joint_trajectory.points.size();
              if (n != 0) {
                total_points += n;
                wire_insert_total_stage += 1;
                wire_insert_stages_array.push_back(n);
                printf("Joint Trajectory Added %zu Points and current wire_insert_total_stage %zu\n", n, wire_insert_total_stage);
              }
              for (const trajectory_msgs::msg::JointTrajectoryPoint &waypoint : joint_trajectory.points)
                flattenTrajectory(waypoint, flat);
            }
        }
          // Testing only joint trajectory
        if(writeJbiJointFlatten(path,"WIRE_INSERTION_JOINT_ROS",flat,10)){
            printf("JBI Exported\n");
        }else{
            RCLCPP_WARN(self->get_logger(), "JBI Export Failed\n");
            printf("JBI Failed\n");
        }

        for (const auto &stage : self->wireInsertion_pose_solution) {

          if(stage.stage_id == 3) continue;
            total_points += stage.poses.size();

          if(stage.poses.size() != 0){
            wire_insert_total_stage += 1;
            wire_insert_stages_array.push_back(stage.poses.size());
            printf("Pose Trajectory Added %zu Points and current wire_insert_total_stage %zu\n", stage.poses.size(), wire_insert_total_stage );
          }

          for (const auto &pose : stage.poses){
                flattenPose(pose, flat);        
          }


        }


        break;

      case WIREROUTING: 

        for (const auto &stage : self->wireRouting_pose_solution) {

          total_points += stage.poses.size();
          if(stage.poses.size() != 0){
            wire_insert_total_stage += 1;
            wire_insert_stages_array.push_back(stage.poses.size());
            printf("Added %zu Points and current wire_insert_total_stage %zu\n", stage.poses.size(), wire_insert_total_stage );
          }

          for (const auto &pose : stage.poses){
                flattenPose(pose, flat);
          }

        }

        if(writeJbiFlatten(path,"WIRE_INSERTION_ROS",flat,10)){
            printf("JBI Exported\n");
        }else{
            RCLCPP_WARN(self->get_logger(), "JBI Export Failed\n");
            printf("JBI Failed\n");
        }

        break;

      default:            
        return UA_STATUSCODE_BADINVALIDARGUMENT;
    }
  } // locks released here

  if (flat.size() > CAPACITY) {
    printf("trajectory too long: %zu points, PLC holds %zu\n", total_points, CAPACITY / VALS);
    return UA_STATUSCODE_BADOUTOFRANGE;
  }
  
  wire_insert_stages_array.resize(20, 0.0);
  flat.resize(CAPACITY, 0.0);

  // --- method output: return the same array, dims consistent with its length
  UA_StatusCode rc = UA_Variant_setArrayCopy(output, flat.data(), flat.size(),
                                             &UA_TYPES[UA_TYPES_FLOAT]);
  if (rc != UA_STATUSCODE_GOOD) return rc;
  UA_UInt32 *dims = static_cast<UA_UInt32 *>(UA_Array_new(2, &UA_TYPES[UA_TYPES_UINT32]));
  dims[0] = static_cast<UA_UInt32>(CAPACITY / VALS);
  dims[1] = static_cast<UA_UInt32>(VALS);
  output->arrayDimensions = dims;
  output->arrayDimensionsSize = 2;

  // --- connect to PLC (always cleaned up, on every path)
  UA_Client *client = self->init_opcua_client();
  if (!client) {
    return UA_STATUSCODE_BADOUTOFMEMORY;
  }

  rc = UA_Client_connect(client, "opc.tcp://192.168.179.10:4840");

  if (rc != UA_STATUSCODE_GOOD) {
      UA_Client_disconnect(client); 
      UA_Client_delete(client);
    return rc; 
  }

  UA_UInt16 nsIf = 4;
  UA_String uri = UA_STRING_STATIC("http://PosTable_Transfer");
  if (UA_Client_NamespaceGetIndex(client, &uri, &nsIf) != UA_STATUSCODE_GOOD)
    printf("namespace lookup failed, using fallback ns=%u\n", nsIf);

  UA_NodeId target;
  switch (requested_transfer) {
    case WIREINSERTION: target = UA_NODEID_NUMERIC(nsIf, 12);   break;   // verify in UAExpert
    case WIREROUTING:   target = UA_NODEID_NUMERIC(nsIf, 1236); break;
    default:          
       UA_Client_disconnect(client); 
       UA_Client_delete(client); 
       return UA_STATUSCODE_BADINVALIDARGUMENT;
  }

  printf("Connection Successful \n");

  UA_NodeId wire_insert_pos_opcua_size_ = UA_NODEID_NUMERIC(nsIf, 1213);   
  UA_NodeId wire_insert_stages_ = UA_NODEID_NUMERIC(nsIf, 1215); 
  UA_NodeId wire_insert_total_stage_ = UA_NODEID_NUMERIC(nsIf, 1214); 

  // --- 1) data
  {
    UA_Variant w;
    UA_Variant_setArray(&w, flat.data(), flat.size(), &UA_TYPES[UA_TYPES_FLOAT]);
    rc = UA_Client_writeValueAttribute(client, target, &w);
    if (rc != UA_STATUSCODE_GOOD) {
      printf("write data failed: %s\n", UA_StatusCode_name(rc));
      
       UA_Client_disconnect(client); 
       UA_Client_delete(client);
      return rc;
    }
    printf("Trajectory succesfully written\n");

  // ---  2)  meta data
  // ---   wire_insert_pos_opcua_size

    UA_Int32 total_points_ = (UA_Int32)total_points;
    UA_Variant vc; 
    UA_Variant_setScalar(&vc, &total_points_, &UA_TYPES[UA_TYPES_INT32]);
    rc = UA_Client_writeValueAttribute(client, wire_insert_pos_opcua_size_ , &vc);
    if (rc != UA_STATUSCODE_GOOD) { 
      printf("wire_insert_pos_opcua_size write failed: %s\n", UA_StatusCode_name(rc));
      UA_Client_disconnect(client); 
      UA_Client_delete(client);
      return rc;
    }
    printf("wire_insert_pos_opcua_size succesfully written");


  // ---   wire_insert_total_stage

    UA_Int32 total_stage_  = (UA_Int32)wire_insert_total_stage;
    UA_Variant_setScalar(&vc, &total_stage_ , &UA_TYPES[UA_TYPES_INT32]);
    rc = UA_Client_writeValueAttribute(client, wire_insert_total_stage_ , &vc);
    if (rc != UA_STATUSCODE_GOOD) { 
      printf("wire_insert_total_stage write failed: %s\n", UA_StatusCode_name(rc));
      UA_Client_disconnect(client); 
      UA_Client_delete(client);
      return rc;
    }
    printf("wire_insert_total_stage succesfully written");

  // ---   wire_insert_stages_array

    UA_Variant_setArray(&w, wire_insert_stages_array.data(), wire_insert_stages_array.size(), &UA_TYPES[UA_TYPES_INT32]);
    rc = UA_Client_writeValueAttribute(client, wire_insert_stages_, &w);
    if (rc != UA_STATUSCODE_GOOD) {
      printf("wire_insert_stages_array write failed: %s\n", UA_StatusCode_name(rc));
      UA_Client_disconnect(client); 
      UA_Client_delete(client);
      return rc;
    }
  }

  UA_Client_disconnect(client);
  UA_Client_delete(client);
  return UA_STATUSCODE_GOOD;
}

void OpcuaServer::addTransferTrajectoryMethod(UA_Server *server)
{
  UA_Argument inputArgument;
  UA_Argument_init(&inputArgument);
  inputArgument.description = UA_LOCALIZEDTEXT("en-US", "Call to transfer current trajectories: \n0:WireInsertion\n1:WireRouting");
  inputArgument.name = UA_STRING("Transfer Request:");
  inputArgument.dataType = UA_TYPES[UA_TYPES_INT32].typeId;
  inputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_Argument outputArgument;
  UA_Argument_init(&outputArgument);
  outputArgument.description = UA_LOCALIZEDTEXT("en-US", "Result");
  outputArgument.name = UA_STRING("Transfer Result");
  outputArgument.dataType = UA_TYPES[UA_TYPES_FLOAT].typeId;
  outputArgument.valueRank = UA_VALUERANK_TWO_DIMENSIONS;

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
                          1, &inputArgument, 1, &outputArgument,
                          /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addTransferCurrentWiringTrajectory called");
}

/*******************************Server init*******************************/
UA_Server *OpcuaServer::init_opcua_server()
{
  UA_Server *server = UA_Server_new();  
  addWireInsertionMethod(server);
  addWireInsertionStageIDsArray(server);
  addWiringMethod(server);
  addWireRoutingMethod(server);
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