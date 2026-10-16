<<<<<<< HEAD
#include "opcua_server/opcua_server_node.hpp"
#include <chrono>
#include <thread>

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
/*******************************WireInsertion trigger method*******************************/
UA_StatusCode OpcuaServer::wireInsertionMethodCallback(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t, const UA_Variant *input,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);

  const UA_Double *positionArray = static_cast<UA_Double *>(input[0].data);
  const UA_Double *orientationArray = static_cast<UA_Double *>(input[1].data);

  geometry_msgs::msg::PoseStamped target_pose;
  target_pose.header.frame_id = "cabinet_frame";
  target_pose.pose.position.x = positionArray[0];
  target_pose.pose.position.y = positionArray[1];
  target_pose.pose.position.z = positionArray[2];
  target_pose.pose.orientation.x = orientationArray[0];
  target_pose.pose.orientation.y = orientationArray[1];
  target_pose.pose.orientation.z = orientationArray[2];
  target_pose.pose.orientation.w = orientationArray[3];

  bool ok = self->callWireInsertionService(target_pose);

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
  UA_Argument inputArguments[2];

  UA_Argument_init(&inputArguments[0]);
  inputArguments[0].description = UA_LOCALIZEDTEXT("en-US", "Position double[3] array");
  inputArguments[0].name = UA_STRING("Position");
  inputArguments[0].dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
  inputArguments[0].valueRank = UA_VALUERANK_ONE_DIMENSION;
  UA_UInt32 pInputDimension0 = 3;
  inputArguments[0].arrayDimensionsSize = 1;
  inputArguments[0].arrayDimensions = &pInputDimension0;

  UA_Argument_init(&inputArguments[1]);
  inputArguments[1].description = UA_LOCALIZEDTEXT("en-US", "Orientation double[4] array (x,y,z,w)");
  inputArguments[1].name = UA_STRING("Orientation");
  inputArguments[1].dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
  inputArguments[1].valueRank = UA_VALUERANK_ONE_DIMENSION;
  UA_UInt32 pInputDimension1 = 4;
  inputArguments[1].arrayDimensionsSize = 1;
  inputArguments[1].arrayDimensions = &pInputDimension1;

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
                          2, inputArguments, 1, &outputArgument,
                          /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addWireInsertionMethod called");
}

/*******************************WireRouting trigger method*******************************/
UA_StatusCode OpcuaServer::wireRoutingMethodCallback(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t, const UA_Variant *input,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);

  const UA_Variant &positionsVar = input[0];
  const UA_Variant &orientationsVar = input[1];

  const UA_Double *positionArray = static_cast<UA_Double *>(input[0].data);
  const UA_Double *orientationArray = static_cast<UA_Double *>(input[1].data);

  UA_UInt32 num_poses = positionsVar.arrayDimensions[0];
  std::vector<geometry_msgs::msg::PoseStamped> target_poses;
  target_poses.reserve(num_poses);

  for (UA_UInt32 i = 0; i < num_poses; ++i)
  {
    geometry_msgs::msg::PoseStamped poseStamp;
    poseStamp.header.frame_id = "cabinet_frame";
    poseStamp.pose.position.x = positionArray[i * 3];
    poseStamp.pose.position.y = positionArray[i * 3 + 1];
    poseStamp.pose.position.z = positionArray[i * 3 + 2];
    poseStamp.pose.orientation.x = orientationArray[i * 4];
    poseStamp.pose.orientation.y = orientationArray[i * 4 + 1];
    poseStamp.pose.orientation.z = orientationArray[i * 4 + 2];
    poseStamp.pose.orientation.w = orientationArray[i * 4 + 3];
    target_poses.push_back(poseStamp);
  }

  bool ok = self->callWireRoutingService(target_poses);

  UA_String ret = ok
                      ? UA_STRING_ALLOC("Update wireRouting StageID and Trajectory Success")
                      : UA_STRING_ALLOC("Update wireRouting StageID and Trajectory Failed");

  UA_Variant_setScalarCopy(output, &ret, &UA_TYPES[UA_TYPES_STRING]);
  UA_String_clear(&ret);
  UA_LOG_INFO(UA_Log_Stdout, UA_LOGCATEGORY_SERVER, "WireRouting method was called");

  return UA_STATUSCODE_GOOD;
}

void OpcuaServer::addWireRoutingMethod(UA_Server *server)
{
  UA_Argument inputArguments[2];

  UA_Argument_init(&inputArguments[0]);
  inputArguments[0].description = UA_LOCALIZEDTEXT("en-US", "Position double[3] array");
  inputArguments[0].name = UA_STRING("Position Array");
  inputArguments[0].dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
  inputArguments[0].valueRank = UA_VALUERANK_ONE_DIMENSION;
  UA_UInt32 posDims[2] = {0, 0};
  inputArguments[0].arrayDimensionsSize = 2;
  inputArguments[0].arrayDimensions = posDims;

  UA_Argument_init(&inputArguments[1]);
  inputArguments[1].description = UA_LOCALIZEDTEXT("en-US", "Orientation double[4] array (x,y,z,w)");
  inputArguments[1].name = UA_STRING("Orientation Array");
  inputArguments[1].dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
  inputArguments[1].valueRank = UA_VALUERANK_ONE_DIMENSION;
  UA_UInt32 oriDims[2] = {0, 0};
  inputArguments[1].arrayDimensionsSize = 2;
  inputArguments[1].arrayDimensions = oriDims;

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
                          2, inputArguments, 1, &outputArgument,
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

UA_StatusCode OpcuaServer::writeCurrentStageIDsArray(UA_Server *server,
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
  stageIdsDataSource.write = writeCurrentStageIDsArray;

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
  stageIdsDataSource.write = writeCurrentStageIDsArray;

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
static void flattenPose(const geometry_msgs::msg::Pose &pose, std::vector<UA_Double> &flat){

    flat.push_back(pose.position.x);
    flat.push_back(pose.position.y);
    flat.push_back(pose.position.z);
    flat.push_back(pose.orientation.x);
    flat.push_back(pose.orientation.y);
    flat.push_back(pose.orientation.z);
    flat.push_back(pose.orientation.w);

}
/*******************************GetTrajectoryPositions(stage_id)*******************************/

UA_StatusCode OpcuaServer::getTrajectoryPoseWireInsertionMethodCallback(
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

    std::vector<UA_Double> flat;
    flat.reserve(sub_pose_solution.poses.size() * 7); // Pose: 3 Orientation: 4

    for (const auto &pose : sub_pose_solution.poses)
    {
      flattenPose(pose, flat);
    }

    UA_StatusCode retval = UA_Variant_setArrayCopy(
        output, flat.data(), flat.size(), &UA_TYPES[UA_TYPES_DOUBLE]);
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

void OpcuaServer::addGetTrajectoryPoseWireInsertionMethod(UA_Server *server)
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
  outputArgument.dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
  outputArgument.valueRank = UA_VALUERANK_TWO_DIMENSIONS;

  UA_MethodAttributes attr = UA_MethodAttributes_default;
  attr.description = UA_LOCALIZEDTEXT("en-US", "GetWireInsertionTrajectoryPose");
  attr.displayName = UA_LOCALIZEDTEXT("en-US", "GetWireInsertionTrajectoryPose");
  attr.executable = true;
  attr.userExecutable = true;

  UA_Server_addMethodNode(server, UA_NODEID_STRING(1, "GetWireInsertionTrajectoryPose"),
                          UA_NS0ID(OBJECTSFOLDER),
                          UA_NS0ID(HASCOMPONENT),
                          UA_QUALIFIEDNAME(1, "GetWireInsertionTrajectoryPose"),
                          attr, &getTrajectoryPoseWireInsertionMethodCallback,
                          1, &inputArgument, 1, &outputArgument,
                          /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addGetTrajectoryPoseWireInsertionMethod called");
}

UA_StatusCode OpcuaServer::getTrajectoryPoseWireRoutingMethodCallback(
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

    std::vector<UA_Double> flat;
    flat.reserve(sub_pose_solution.poses.size() * 7); // Pose: 3 Orientation: 4

    for (const auto &pose : sub_pose_solution.poses)
    {
      flattenPose(pose, flat);
    }

    UA_StatusCode retval = UA_Variant_setArrayCopy(
        output, flat.data(), flat.size(), &UA_TYPES[UA_TYPES_DOUBLE]);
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

void OpcuaServer::addGetTrajectoryPoseWireRoutingMethod(UA_Server *server)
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
  outputArgument.dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
  outputArgument.valueRank = UA_VALUERANK_TWO_DIMENSIONS;

  UA_MethodAttributes attr = UA_MethodAttributes_default;
  attr.description = UA_LOCALIZEDTEXT("en-US", "GetWireRoutingTrajectoryPose");
  attr.displayName = UA_LOCALIZEDTEXT("en-US", "GetWireRoutingTrajectoryPose");
  attr.executable = true;
  attr.userExecutable = true;

  UA_Server_addMethodNode(server, UA_NODEID_STRING(1, "GetWireRoutingTrajectoryPose"),
                          UA_NS0ID(OBJECTSFOLDER),
                          UA_NS0ID(HASCOMPONENT),
                          UA_QUALIFIEDNAME(1, "GetWireRoutingTrajectoryPose"),
                          attr, &getTrajectoryPoseWireRoutingMethodCallback,
                          1, &inputArgument, 1, &outputArgument,
                          /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addGetTrajectoryPoseWireRoutingMethod called");
}

/*Transfer ROS Trajectory to the PLC Controller*/
UA_StatusCode OpcuaServer::transferTrajectoryMethodCallback(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t, const UA_Variant *input,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);
  UA_UInt32 requested_tranfer = *static_cast<UA_UInt32 *>(input[0].data);

  std::lock_guard<std::mutex> lock_wireInsertion(self->cache_mutex_wireInsertion_pose_solution);
  std::lock_guard<std::mutex> lock_wireRouting(self->cache_mutex_wireRouting_pose_solution);
  
  std::vector<UA_Double> flat;
  size_t total_point = 0;
  std::vector<wiring_node::msg::StagePoses> *pose_solutions = nullptr;

  switch (requested_tranfer)
  {
    case WIREINSERTION:
      pose_solutions = &self->wireInsertion_pose_solution;
      break;

    case WIREROUTING:
      pose_solutions = &self->wireRouting_pose_solution;
      break;

    default:
      return UA_STATUSCODE_BADINVALIDARGUMENT;
  }

  for (const auto &sub_pose_solution : *pose_solutions)
  {
      total_point += sub_pose_solution.poses.size();
      for (const auto &pose : sub_pose_solution.poses)
      {
        flattenPose(pose, flat);
      }
  }

  UA_StatusCode retval = UA_Variant_setArrayCopy(
      output, flat.data(), flat.size(), &UA_TYPES[UA_TYPES_DOUBLE]);
  if (retval != UA_STATUSCODE_GOOD)
  {
    return retval;
  }
      // Stage containes trajectories
  UA_UInt32 *dims = static_cast<UA_UInt32 *>(UA_Array_new(2, &UA_TYPES[UA_TYPES_UINT32]));
  dims[0] = static_cast<UA_UInt32>(total_point);
  dims[1] = static_cast<UA_UInt32>(7);
  output->arrayDimensions = dims;
  output->arrayDimensionsSize = 2;
  /*Connect to external PLC OPCUA Server*/
  // UA_Client *client = self->init_opcua_client();
  // UA_StatusCode status = UA_Client_connect(client, "opc.tcp://localhost:4840");
  // if (status != UA_STATUSCODE_GOOD)
  // {
  //   UA_Client_delete(client);
  //   return status;
  //   /*Write to the PosTable*/
  // }
  return UA_STATUSCODE_GOOD;
}

void OpcuaServer::addTransferTrajectoryMethod(UA_Server *server)
{
  UA_Argument inputArgument;
  UA_Argument_init(&inputArgument);
  inputArgument.description = UA_LOCALIZEDTEXT("en-US", "Call to transfer current trajectories: \n0:WireInsertion\n1:WireRouting");
  inputArgument.name = UA_STRING("Transfer Request:");
  inputArgument.dataType = UA_TYPES[UA_TYPES_UINT32].typeId;
  inputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_Argument outputArgument;
  UA_Argument_init(&outputArgument);
  outputArgument.description = UA_LOCALIZEDTEXT("en-US", "Result");
  outputArgument.name = UA_STRING("Transfer Result");
  outputArgument.dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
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
  addWireRoutingMethod(server);
  addWireRoutingStageIDsArray(server);
  addGetTrajectoryPoseWireInsertionMethod(server);
  addGetTrajectoryPoseWireRoutingMethod(server);
  addTransferTrajectoryMethod(server);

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
=======
#include "opcua_server/opcua_server_node.hpp"
#include <chrono>
#include <thread>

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
/*******************************WireInsertion trigger method*******************************/
UA_StatusCode OpcuaServer::wireInsertionMethodCallback(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t, const UA_Variant *input,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);

  const UA_Double *positionArray = static_cast<UA_Double *>(input[0].data);
  const UA_Double *orientationArray = static_cast<UA_Double *>(input[1].data);

  geometry_msgs::msg::PoseStamped target_pose;
  target_pose.header.frame_id = "cabinet_frame";
  target_pose.pose.position.x = positionArray[0];
  target_pose.pose.position.y = positionArray[1];
  target_pose.pose.position.z = positionArray[2];
  target_pose.pose.orientation.x = orientationArray[0];
  target_pose.pose.orientation.y = orientationArray[1];
  target_pose.pose.orientation.z = orientationArray[2];
  target_pose.pose.orientation.w = orientationArray[3];

  bool ok = self->callWireInsertionService(target_pose);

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
  UA_Argument inputArguments[2];

  UA_Argument_init(&inputArguments[0]);
  inputArguments[0].description = UA_LOCALIZEDTEXT("en-US", "Position double[3] array");
  inputArguments[0].name = UA_STRING("Position");
  inputArguments[0].dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
  inputArguments[0].valueRank = UA_VALUERANK_ONE_DIMENSION;
  UA_UInt32 pInputDimension0 = 3;
  inputArguments[0].arrayDimensionsSize = 1;
  inputArguments[0].arrayDimensions = &pInputDimension0;

  UA_Argument_init(&inputArguments[1]);
  inputArguments[1].description = UA_LOCALIZEDTEXT("en-US", "Orientation double[4] array (x,y,z,w)");
  inputArguments[1].name = UA_STRING("Orientation");
  inputArguments[1].dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
  inputArguments[1].valueRank = UA_VALUERANK_ONE_DIMENSION;
  UA_UInt32 pInputDimension1 = 4;
  inputArguments[1].arrayDimensionsSize = 1;
  inputArguments[1].arrayDimensions = &pInputDimension1;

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
                          2, inputArguments, 1, &outputArgument,
                          /*nodeContext=*/this, NULL);

  RCLCPP_INFO(this->get_logger(), "addWireInsertionMethod called");
}

/*******************************WireRouting trigger method*******************************/
UA_StatusCode OpcuaServer::wireRoutingMethodCallback(
    UA_Server *, const UA_NodeId *, void *,
    const UA_NodeId *, void *methodContext,
    const UA_NodeId *, void *,
    size_t, const UA_Variant *input,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);

  const UA_Variant &positionsVar = input[0];
  const UA_Variant &orientationsVar = input[1];

  const UA_Double *positionArray = static_cast<UA_Double *>(input[0].data);
  const UA_Double *orientationArray = static_cast<UA_Double *>(input[1].data);

  UA_UInt32 num_poses = positionsVar.arrayDimensions[0];
  std::vector<geometry_msgs::msg::PoseStamped> target_poses;
  target_poses.reserve(num_poses);

  for (UA_UInt32 i = 0; i < num_poses; ++i)
  {
    geometry_msgs::msg::PoseStamped poseStamp;
    poseStamp.header.frame_id = "cabinet_frame";
    poseStamp.pose.position.x = positionArray[i * 3];
    poseStamp.pose.position.y = positionArray[i * 3 + 1];
    poseStamp.pose.position.z = positionArray[i * 3 + 2];
    poseStamp.pose.orientation.x = orientationArray[i * 4];
    poseStamp.pose.orientation.y = orientationArray[i * 4 + 1];
    poseStamp.pose.orientation.z = orientationArray[i * 4 + 2];
    poseStamp.pose.orientation.w = orientationArray[i * 4 + 3];
    target_poses.push_back(poseStamp);
  }

  bool ok = self->callWireRoutingService(target_poses);

  UA_String ret = ok
                      ? UA_STRING_ALLOC("Update wireRouting StageID and Trajectory Success")
                      : UA_STRING_ALLOC("Update wireRouting StageID and Trajectory Failed");

  UA_Variant_setScalarCopy(output, &ret, &UA_TYPES[UA_TYPES_STRING]);
  UA_String_clear(&ret);
  UA_LOG_INFO(UA_Log_Stdout, UA_LOGCATEGORY_SERVER, "WireRouting method was called");

  return UA_STATUSCODE_GOOD;
}

void OpcuaServer::addWireRoutingMethod(UA_Server *server)
{
  UA_Argument inputArguments[2];

  UA_Argument_init(&inputArguments[0]);
  inputArguments[0].description = UA_LOCALIZEDTEXT("en-US", "Position double[3] array");
  inputArguments[0].name = UA_STRING("Position Array");
  inputArguments[0].dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
  inputArguments[0].valueRank = UA_VALUERANK_ONE_DIMENSION;
  UA_UInt32 posDims[2] = {0, 0};
  inputArguments[0].arrayDimensionsSize = 2;
  inputArguments[0].arrayDimensions = posDims;

  UA_Argument_init(&inputArguments[1]);
  inputArguments[1].description = UA_LOCALIZEDTEXT("en-US", "Orientation double[4] array (x,y,z,w)");
  inputArguments[1].name = UA_STRING("Orientation Array");
  inputArguments[1].dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
  inputArguments[1].valueRank = UA_VALUERANK_ONE_DIMENSION;
  UA_UInt32 oriDims[2] = {0, 0};
  inputArguments[1].arrayDimensionsSize = 2;
  inputArguments[1].arrayDimensions = oriDims;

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
                          2, inputArguments, 1, &outputArgument,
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
static void flattenPose(const geometry_msgs::msg::Pose &pose, std::vector<UA_Double> &flat){

    flat.push_back(pose.position.x);
    flat.push_back(pose.position.y);
    flat.push_back(pose.position.z);
    flat.push_back(pose.orientation.x);
    flat.push_back(pose.orientation.y);
    flat.push_back(pose.orientation.z);
    flat.push_back(pose.orientation.w);

}
/*******************************PoseTrajectory live variable*******************************/
UA_StatusCode OpcuaServer::readCurrentWireRoutingPoseArray(
      UA_Server *server, const UA_NodeId *sessionId, void *sessionContext,
      const UA_NodeId *nodeId, void *nodeContext, UA_Boolean includeSourceTimeStamp,
      const UA_NumericRange *range, UA_DataValue *value){

    auto *self = static_cast<OpcuaServer *>(nodeContext);

    std::lock_guard<std::mutex> lock_wireInsertion(self->cache_mutex_wireRouting_pose_solution);
    
    std::vector<UA_Double> flat;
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
      &UA_TYPES[UA_TYPES_DOUBLE]);
      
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
  attr.dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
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
    
    std::vector<UA_Double> flat;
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
      &UA_TYPES[UA_TYPES_DOUBLE]);
      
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
  attr.dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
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

    std::vector<UA_Double> flat;
    flat.reserve(sub_pose_solution.poses.size() * 7); // Pose: 3 Orientation: 4

    for (const auto &pose : sub_pose_solution.poses)
    {
      flattenPose(pose, flat);
    }

    UA_StatusCode retval = UA_Variant_setArrayCopy(
        output, flat.data(), flat.size(), &UA_TYPES[UA_TYPES_DOUBLE]);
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
  outputArgument.dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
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

    std::vector<UA_Double> flat;
    flat.reserve(sub_pose_solution.poses.size() * 7); // Pose: 3 Orientation: 4

    for (const auto &pose : sub_pose_solution.poses)
    {
      flattenPose(pose, flat);
    }

    UA_StatusCode retval = UA_Variant_setArrayCopy(
        output, flat.data(), flat.size(), &UA_TYPES[UA_TYPES_DOUBLE]);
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
  outputArgument.dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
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
    size_t, const UA_Variant *input,
    size_t, UA_Variant *output)
{
  auto *self = static_cast<OpcuaServer *>(methodContext);
  UA_UInt32 requested_tranfer = *static_cast<UA_UInt32 *>(input[0].data);

  std::lock_guard<std::mutex> lock_wireInsertion(self->cache_mutex_wireInsertion_pose_solution);
  std::lock_guard<std::mutex> lock_wireRouting(self->cache_mutex_wireRouting_pose_solution);
  
  std::vector<UA_Double> flat;
  size_t total_point = 0;
  std::vector<wiring_node::msg::StagePoses> *pose_solutions = nullptr;

  switch (requested_tranfer)
  {
    case WIREINSERTION:
      pose_solutions = &self->wireInsertion_pose_solution;
      break;

    case WIREROUTING:
      pose_solutions = &self->wireRouting_pose_solution;
      break;

    default:
      return UA_STATUSCODE_BADINVALIDARGUMENT;
  }

  for (const auto &sub_pose_solution : *pose_solutions)
  {
      total_point += sub_pose_solution.poses.size();
      for (const auto &pose : sub_pose_solution.poses)
      {
        flattenPose(pose, flat);
      }
  }

  UA_StatusCode retval = UA_Variant_setArrayCopy(
      output, flat.data(), flat.size(), &UA_TYPES[UA_TYPES_DOUBLE]);
  if (retval != UA_STATUSCODE_GOOD)
  {
    return retval;
  }
      // Stage containes trajectories
  UA_UInt32 *dims = static_cast<UA_UInt32 *>(UA_Array_new(2, &UA_TYPES[UA_TYPES_UINT32]));
  dims[0] = static_cast<UA_UInt32>(total_point);
  dims[1] = static_cast<UA_UInt32>(7);
  output->arrayDimensions = dims;
  output->arrayDimensionsSize = 2;
  /*Connect to external PLC OPCUA Server*/
  // UA_Client *client = self->init_opcua_client();
  // UA_StatusCode status = UA_Client_connect(client, "opc.tcp://localhost:4840");
  // if (status != UA_STATUSCODE_GOOD)
  // {
  //   UA_Client_delete(client);
  //   return status;
  //   /*Write to the PosTable*/
  // }
  return UA_STATUSCODE_GOOD;
}

void OpcuaServer::addTransferTrajectoryMethod(UA_Server *server)
{
  UA_Argument inputArgument;
  UA_Argument_init(&inputArgument);
  inputArgument.description = UA_LOCALIZEDTEXT("en-US", "Call to transfer current trajectories: \n0:WireInsertion\n1:WireRouting");
  inputArgument.name = UA_STRING("Transfer Request:");
  inputArgument.dataType = UA_TYPES[UA_TYPES_UINT32].typeId;
  inputArgument.valueRank = UA_VALUERANK_SCALAR;

  UA_Argument outputArgument;
  UA_Argument_init(&outputArgument);
  outputArgument.description = UA_LOCALIZEDTEXT("en-US", "Result");
  outputArgument.name = UA_STRING("Transfer Result");
  outputArgument.dataType = UA_TYPES[UA_TYPES_DOUBLE].typeId;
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
>>>>>>> e426104e3e2ce0d6fd35f26556f3b2a342ceb75a
}