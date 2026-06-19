# CMake generated Testfile for 
# Source directory: /root/ws_moveit/src/mujoco_ros2_control/mujoco_ros2_control_plugins
# Build directory: /root/ws_moveit/build/mujoco_ros2_control_plugins
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(test_external_wrench_plugin "/usr/bin/python3" "-u" "/opt/ros/humble/share/ament_cmake_test/cmake/run_test.py" "/root/ws_moveit/build/mujoco_ros2_control_plugins/test_results/mujoco_ros2_control_plugins/test_external_wrench_plugin.gtest.xml" "--package-name" "mujoco_ros2_control_plugins" "--output-file" "/root/ws_moveit/build/mujoco_ros2_control_plugins/ament_cmake_gtest/test_external_wrench_plugin.txt" "--command" "/root/ws_moveit/build/mujoco_ros2_control_plugins/test_external_wrench_plugin" "--gtest_output=xml:/root/ws_moveit/build/mujoco_ros2_control_plugins/test_results/mujoco_ros2_control_plugins/test_external_wrench_plugin.gtest.xml")
set_tests_properties(test_external_wrench_plugin PROPERTIES  LABELS "gtest" REQUIRED_FILES "/root/ws_moveit/build/mujoco_ros2_control_plugins/test_external_wrench_plugin" TIMEOUT "60" WORKING_DIRECTORY "/root/ws_moveit/build/mujoco_ros2_control_plugins" _BACKTRACE_TRIPLES "/opt/ros/humble/share/ament_cmake_test/cmake/ament_add_test.cmake;125;add_test;/opt/ros/humble/share/ament_cmake_gtest/cmake/ament_add_gtest_test.cmake;86;ament_add_test;/opt/ros/humble/share/ament_cmake_gtest/cmake/ament_add_gtest.cmake;93;ament_add_gtest_test;/root/ws_moveit/src/mujoco_ros2_control/mujoco_ros2_control_plugins/CMakeLists.txt;66;ament_add_gtest;/root/ws_moveit/src/mujoco_ros2_control/mujoco_ros2_control_plugins/CMakeLists.txt;0;")
subdirs("gtest")
