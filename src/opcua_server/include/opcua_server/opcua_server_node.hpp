#ifndef WIRING_SERVER_HPP_
#define WIRING_SERVER_HPP_

#include "rclcpp/rclcpp.hpp"
#include <memory>

class OpcuaServer : public rclcpp::Node
{
public:
  explicit OpcuaServer(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  int init(); // return status of the opcua server

private:

};

#endif // WIRING_SERVER_HPP_