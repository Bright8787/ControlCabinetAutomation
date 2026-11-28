cmake_minimum_required(VERSION 3.8)
project(wiring_node)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_srvs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(moveit_msgs REQUIRED)
find_package(moveit_ros_planning_interface REQUIRED)
find_package(moveit_task_constructor_core REQUIRED)
find_package(moveit_task_constructor_msgs REQUIRED)
find_package(moveit_visual_tools REQUIRED)
find_package(geometric_shapes REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(opw_kinematics REQUIRED)
find_package(tf2_eigen REQUIRED)
find_package(visualization_msgs REQUIRED)
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/StagePoses.msg"
  "srv/PlanPath.srv"
  "srv/WireInsert.srv"
  "srv/MeshToPath.srv"
  DEPENDENCIES geometry_msgs moveit_msgs moveit_task_constructor_msgs
)

# Exported library: other packages (e.g. opcua_server) link against this to
# call writeJbi()/writeJbiFlatten() declared in include/wiring_node/job_exporter.hpp
add_library(job_exporter src/job_exporter.cpp)
target_include_directories(job_exporter PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
ament_target_dependencies(job_exporter
  rclcpp
  geometry_msgs
  tf2_eigen
)

add_executable(wiring_server
  src/wiring_server.cpp
  src/global_planner.cpp
)
target_include_directories(wiring_server PUBLIC include)
ament_target_dependencies(wiring_server
  rclcpp
  std_srvs
  geometry_msgs
  tf2_geometry_msgs
  moveit_msgs
  moveit_ros_planning_interface
  moveit_task_constructor_core
  moveit_visual_tools
  geometric_shapes
  tf2_ros
)
rosidl_get_typesupport_target(cpp_typesupport_target ${PROJECT_NAME} "rosidl_typesupport_cpp")
target_link_libraries(wiring_server "${cpp_typesupport_target}" opw_kinematics::opw_kinematics job_exporter moveit_core::moveit_collision_detection_fcl)
install(TARGETS wiring_server
  DESTINATION lib/${PROJECT_NAME})

install(
  TARGETS job_exporter
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
  INCLUDES DESTINATION include
)

install(DIRECTORY include/
  DESTINATION include
)

install(DIRECTORY launch/
  DESTINATION share/${PROJECT_NAME}/launch
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_export_targets(export_${PROJECT_NAME})
ament_export_dependencies(rclcpp geometry_msgs tf2_eigen)
ament_package()