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
find_package(visualization_msgs REQUIRED)
find_package(rosidl_default_generators REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/StagePoses.msg"
  "srv/PlanPath.srv"
  "srv/WireInsert.srv"
  DEPENDENCIES geometry_msgs moveit_msgs moveit_task_constructor_msgs
)

add_executable(wiring_server src/wiring_server.cpp)
add_executable(wiring_router src/wiring_router.cpp)

set(WIRING_DEPS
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
  visualization_msgs
)

rosidl_get_typesupport_target(cpp_typesupport_target ${PROJECT_NAME} "rosidl_typesupport_cpp")

foreach(target wiring_server wiring_router)
  target_include_directories(${target} PUBLIC include)
  ament_target_dependencies(${target} ${WIRING_DEPS})
  target_link_libraries(${target} "${cpp_typesupport_target}")
endforeach()

install(TARGETS wiring_server wiring_router
  DESTINATION lib/${PROJECT_NAME})

install(DIRECTORY launch/
  DESTINATION share/${PROJECT_NAME}/launch
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()