#include "wiring_node/wiring_server.hpp"

WiringServer::WiringServer()
: Node("wiring_server")
{
  wire_insertion_service_ = this->create_service<std_srvs::srv::SetBool>(
    "wire_insertion",
    std::bind(&WiringServer::wireInsertionService, this,
      std::placeholders::_1, std::placeholders::_2));

  wire_routing_service_ = this->create_service<std_srvs::srv::SetBool>(
    "wire_routing",
    std::bind(&WiringServer::wireRoutingService, this,
      std::placeholders::_1, std::placeholders::_2));

  RCLCPP_INFO(this->get_logger(), "WiringServer ready.");
}

void WiringServer::wireInsertionService(
  const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
  std::shared_ptr<std_srvs::srv::SetBool::Response> response)
{
  RCLCPP_INFO(this->get_logger(), "wireInsertionService called with data=%d", request->data);

  // TODO: implement wire insertion logic here

  response->success = true;
  response->message = "Wire insertion handled successfully";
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
  rclcpp::spin(std::make_shared<WiringServer>());
  rclcpp::shutdown();
  return 0;
}
