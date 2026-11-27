#ifndef OPCUA_SERVER_NODE_HPP_
#define OPCUA_SERVER_NODE_HPP_

#include "rclcpp/rclcpp.hpp"
#include <memory>
#include <mutex>
#include <vector>
#include <cstdint>
#include <string>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <moveit_task_constructor_msgs/msg/solution.hpp>
#include <wiring_node/srv/wire_insert.hpp>
#include <wiring_node/srv/plan_path.hpp>
#include <wiring_node/srv/mesh_to_path.hpp>

#include <open62541/server.h>
#include <open62541/plugin/log_stdout.h>
#include <open62541/client.h>
#include <open62541/client_highlevel.h>
#include <open62541/client_config_default.h>
#include "wiring_node/job_exporter.hpp"


#define WIREINSERTION 0
#define WIREROUTING 1

/* Callback Method is required to be static (From OPC UA 62541), Server attributes is passed through UA_Server Pointer*/

class OpcuaServer : public rclcpp::Node
{
public:
  explicit OpcuaServer(const rclcpp::NodeOptions &options = rclcpp::NodeOptions());
  UA_StatusCode init(); // return status of the opcua server
  UA_Server *init_opcua_server();
  UA_Client *init_opcua_client();

private:
  /* Cached results of the last successful plans, read by the OPC UA query methods below */
  std::mutex cache_mutex_wirePreInsertion_solution;
  std::mutex cache_mutex_wirePostInsertion_solution;
  std::mutex cache_mutex_wireRouting_solution;

  std::mutex cache_mutex_wirePreInsertion_pose_solution;
  std::mutex cache_mutex_wirePostInsertion_pose_solution;
  std::mutex cache_mutex_wireRouting_pose_solution;

  std::mutex cache_mutex_wirePreInsertion_planned_path_solution;
  std::mutex cache_mutex_wirePostInsertion_planned_path_solution;
  std::mutex cache_mutex_wireRouting_planned_path_solution;

  // opcua_server_node.hpp
  static inline std::mutex async_mutex_;
  static void onAsyncCancelled(UA_Server *server, const void *out);
  static inline std::set<const void *> cancelled_ops_;

  std::vector<geometry_msgs::msg::PoseStamped> wirePreInsertion_planned_path_solution;
  std::vector<geometry_msgs::msg::PoseStamped> wirePostInsertion_planned_path_solution;
  std::vector<geometry_msgs::msg::PoseStamped> wireRouting_planned_path_solution;

  std::vector<wiring_node::msg::StagePoses>  wirePreInsertion_pose_solution;
  std::vector<wiring_node::msg::StagePoses>  wirePostInsertion_pose_solution;
  std::vector<wiring_node::msg::StagePoses>  wireRouting_pose_solution;

  moveit_task_constructor_msgs::msg::Solution wirePreInsertion_solution;
  moveit_task_constructor_msgs::msg::Solution wirePostInsertion_solution;
  moveit_task_constructor_msgs::msg::Solution wireRouting_solution;

  std::vector<UA_UInt32> wireInsertionStageIDsArray;
  std::vector<UA_UInt32> wireRoutingStageIDsArray;

  /*ROS2 Wiring Node*/
  rclcpp::Client<wiring_node::srv::WireInsert>::SharedPtr wireInsert_client;
  rclcpp::Client<wiring_node::srv::PlanPath>::SharedPtr planPath_client;
  rclcpp::Client<wiring_node::srv::MeshToPath>::SharedPtr meshToPath_client;

  
  void addWiringServerClients();
  bool callWireInsertionService(const std::vector<geometry_msgs::msg::PoseStamped> &target_pose, const bool isStart);
  bool callWireRoutingService(const std::vector<geometry_msgs::msg::PoseStamped> &target_poses);
  bool callMeshToPathService(const std::string &mesh_name, std::vector<geometry_msgs::msg::PoseStamped> &return_path);

  void updateWireInsertionStageIDsArray(const bool is_start);
  void updateWireRoutingStageIDsArray();


  
  /* --- Wiring trigger method: plans+executes, caches the Solution --- */
  static UA_StatusCode wiringMethodCallback(UA_Server *server,
                                                   const UA_NodeId *sessionId, void *sessionContext,
                                                   const UA_NodeId *methodId, void *methodContext,
                                                   const UA_NodeId *objectId, void *objectContext,
                                                   size_t inputSize, const UA_Variant *input,
                                                   size_t outputSize, UA_Variant *output);
  void addWiringMethod(UA_Server *server);

  /* --- WireInsertion trigger method: plans+executes, caches the Solution --- */
  static UA_StatusCode wireInsertionMethodCallback(UA_Server *server,
                                                   const UA_NodeId *sessionId, void *sessionContext,
                                                   const UA_NodeId *methodId, void *methodContext,
                                                   const UA_NodeId *objectId, void *objectContext,
                                                   size_t inputSize, const UA_Variant *input,
                                                   size_t outputSize, UA_Variant *output);
  void addWireInsertionMethod(UA_Server *server);

  /* --- WireRouting trigger method: plans+executes, caches the Solution --- */
  static UA_StatusCode wireRoutingMethodCallback(UA_Server *server,
                                                 const UA_NodeId *sessionId, void *sessionContext,
                                                 const UA_NodeId *methodId, void *methodContext,
                                                 const UA_NodeId *objectId, void *objectContext,
                                                 size_t inputSize, const UA_Variant *input,
                                                 size_t outputSize, UA_Variant *output);
  void addWireRoutingMethod(UA_Server *server);

  /* --- StageIds: live-readable UInt32[] of the cached solution's stage ids --- */
  static UA_StatusCode readCurrentWireInsertionStageIDsArray(
      UA_Server *server, const UA_NodeId *sessionId, void *sessionContext,
      const UA_NodeId *nodeId, void *nodeContext, UA_Boolean includeSourceTimeStamp,
      const UA_NumericRange *range, UA_DataValue *value);

  void addWireInsertionStageIDsArray(UA_Server *server);
 

  static UA_StatusCode readCurrentWireRoutingStageIDsArray(
      UA_Server *server, const UA_NodeId *sessionId, void *sessionContext,
      const UA_NodeId *nodeId, void *nodeContext, UA_Boolean includeSourceTimeStamp,
      const UA_NumericRange *range, UA_DataValue *value);

  void addWireRoutingStageIDsArray(UA_Server *server);

  static UA_StatusCode writeDummy(UA_Server *server,
                                                 const UA_NodeId *sessionId, void *sessionContext,
                                                 const UA_NodeId *nodeId, void *nodeContext,
                                                 const UA_NumericRange *range, const UA_DataValue *data);
  /* --- GetTrajectoryPositions(stage_id): [points x joints] Double matrix for one stage --- */
  static UA_StatusCode getTrajectoryPoseWireInsertionStageIDMethodCallback(UA_Server *server,
                                                                         const UA_NodeId *sessionId, void *sessionContext,
                                                                         const UA_NodeId *methodId, void *methodContext,
                                                                         const UA_NodeId *objectId, void *objectContext,
                                                                         size_t inputSize, const UA_Variant *input,
                                                                         size_t outputSize, UA_Variant *output);
  void addGetTrajectoryPoseWireInsertionStageIDMethod(UA_Server *server);

  static UA_StatusCode getTrajectoryPoseWireRoutingStageIDMethodCallback(UA_Server *server,
                                                                       const UA_NodeId *sessionId, void *sessionContext,
                                                                       const UA_NodeId *methodId, void *methodContext,
                                                                       const UA_NodeId *objectId, void *objectContext,
                                                                       size_t inputSize, const UA_Variant *input,
                                                                       size_t outputSize, UA_Variant *output);
  void addGetTrajectoryPoseWireRoutingStageIDMethod(UA_Server *server);

  /* --- GetTrajectoryPose : live-readable UInt32[] of the cached solution--- */
  void addGetTrajectoryWireRoutingPoseArrayMethod(UA_Server *server);

  static UA_StatusCode readCurrentWireRoutingPoseArray(
      UA_Server *server, const UA_NodeId *sessionId, void *sessionContext,
      const UA_NodeId *nodeId, void *nodeContext, UA_Boolean includeSourceTimeStamp,
      const UA_NumericRange *range, UA_DataValue *value);

  void addGetTrajectoryWireInsertionPoseArrayMethod(UA_Server *server);

  static UA_StatusCode readCurrentWireInsertionPoseArray(
      UA_Server *server, const UA_NodeId *sessionId, void *sessionContext,
      const UA_NodeId *nodeId, void *nodeContext, UA_Boolean includeSourceTimeStamp,
      const UA_NumericRange *range, UA_DataValue *value);

  /*Transfer ROS Trajectory to the PLC Controller*/
  static UA_StatusCode transferTrajectoryMethodCallback(UA_Server *server,
                                                        const UA_NodeId *sessionId, void *sessionContext,
                                                        const UA_NodeId *methodId, void *methodContext,
                                                        const UA_NodeId *objectId, void *objectContext,
                                                        size_t inputSize, const UA_Variant *input,
                                                        size_t outputSize, UA_Variant *output);
  void addTransferTrajectoryMethod(UA_Server *server);
};

#endif // OPCUA_SERVER_NODE_HPP_