cmake_minimum_required(VERSION 3.8)
project(opcua_server)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 14)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(moveit_msgs REQUIRED)
find_package(moveit_task_constructor_msgs REQUIRED)
find_package(wiring_node REQUIRED)
find_package(open62541 REQUIRED)

add_executable(opcua_server src/opcua_server_node.cpp)
ament_target_dependencies(opcua_server
  rclcpp
  std_msgs
  geometry_msgs
  moveit_msgs
  moveit_task_constructor_msgs
  wiring_node
)

target_link_libraries(opcua_server open62541::open62541)
target_include_directories(opcua_server PUBLIC include)

install(TARGETS
  opcua_server
  DESTINATION lib/${PROJECT_NAME})

ament_package()
