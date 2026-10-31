
#ifndef JOB_EXPORTER_HPP_
#define JOB_EXPORTER_HPP_
#include <array>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <rclcpp/logging.hpp>
#include <cmath>
#include <rclcpp/logging.hpp>
#include <rclcpp/logger.hpp>

bool writeJbi(const std::string &path, const std::string &job_name,  std::vector<geometry_msgs::msg::PoseStamped> poses, double speed_vl = 10.0);

#endif 