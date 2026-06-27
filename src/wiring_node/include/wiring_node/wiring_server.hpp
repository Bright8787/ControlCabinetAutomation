#ifndef WIRING_SERVER_HPP_
#define WIRING_SERVER_HPP_
#include "rclcpp/rclcpp.hpp"
#include <std_srvs/srv/set_bool.hpp>
#include <memory>

class WiringServer : public rclcpp::Node
{
public:
  WiringServer();

private:
  void wireInsertionService(
      const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
      std::shared_ptr<std_srvs::srv::SetBool::Response> response);

  void wireRoutingService(
      const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
      std::shared_ptr<std_srvs::srv::SetBool::Response> response);

  rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr wire_insertion_service_;
  rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr wire_routing_service_;
};

#endif // WIRING_SERVER_HPP_
