#include "wiring_node/job_exporter.hpp"
#include <Eigen/Geometry>
#include <vector>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <tf2_eigen/tf2_eigen.hpp>
#include <tf2_ros/static_transform_broadcaster.h>

namespace {
const rclcpp::Logger LOGGER = rclcpp::get_logger("job_exporter");
const std::array<double, 6> pulses_per_rad = {0,0,0,0,0,0};
}

// pulses: per point [S, L, U, R, B, T] in encoder pulses (robot specific!)
bool writeJbi(const std::string &path, const std::string &job_name,  std::vector<geometry_msgs::msg::PoseStamped> poses, double speed_vl)
{
  std::ofstream f(path, std::ios::binary);
  if (!f) {
    RCLCPP_ERROR(LOGGER, "Cannot open '%s': %s", path.c_str(), std::strerror(errno));
    return false;
  }
  const char *nl = "\r\n";

  f << "/JOB" << nl
    << "//NAME " << job_name << nl
    << "//POS" << nl
    << "///NPOS " << poses.size() << ",0,0,0,0,0" << nl
    << "///USER 7" << nl
    << "///TOOL 6" << nl
    << "///POSTYPE USER" << nl
    << "///RECTAN" << nl
    << "///RCONF 0,0,0,0,0,0,0,0" << nl; 

  for (size_t i = 0; i < poses.size(); ++i)
  {
    auto &p = poses[i].pose;
    p.position.x -= 0.005; // Global offset
    char line[128];
    Eigen::Quaterniond q(p.orientation.w, p.orientation.x, p.orientation.y, p.orientation.z);
    Eigen::Vector3d zyx = q.toRotationMatrix().eulerAngles(2, 1, 0);   // Rz, Ry, Rx
    std::snprintf(line, sizeof(line), "C%05zu=%.3f,%.3f,%.3f,%.4f,%.4f,%.4f", i,
                p.position.x * 1000.0, p.position.y * 1000.0, p.position.z * 1000.0,
                zyx[2] * 180.0 / M_PI, zyx[1] * 180.0 / M_PI, zyx[0] * 180.0 / M_PI);
    f << line << nl;

    RCLCPP_INFO(LOGGER, "Pose Nr. %zu Position: x=%f, y=%f, z=%f\n"
                                  "Orientation: Rx=%f, Ry=%f, Rz=%f\n",
              i,
              p.position.x * 1000,
              p.position.y * 1000,
              p.position.z * 1000,
              zyx[2] * 180 / M_PI, zyx[1] * 180 / M_PI, zyx[0] * 180 / M_PI
              );
  }

  const std::time_t now = std::time(nullptr);
  f << "//INST" << nl
    << "///DATE " << std::put_time(std::localtime(&now), "%Y/%m/%d %H:%M") << nl
    << "///ATTR SC,RW,RJ" << nl
    << "////FRAME USER 7" << nl
    << "///GROUP1 RB1" << nl
    << "NOP" << nl;

  for (size_t i = 0; i < poses.size(); ++i)
  {
    char line[64];
    std::snprintf(line, sizeof(line), "MOVL C%05zu V=%.1f", i, speed_vl);
    f << line << nl;
  }
  f << "END" << nl;

  return static_cast<bool>(f);    // false if a write failed (disk full, permissions, ...)
}

bool writeJbiFlatten(const std::string &path, const std::string &job_name,  std::vector<float> poses, double speed_vl)
{
  if (poses.size() % 6 != 0) {
    RCLCPP_ERROR(LOGGER, "writeJbiFlatten: poses.size()=%zu is not a multiple of 6", poses.size());
    return false;
  }
  const size_t num_poses = poses.size() / 6;

  std::ofstream f(path, std::ios::binary);
  if (!f) {
    RCLCPP_ERROR(LOGGER, "Cannot open '%s': %s", path.c_str(), std::strerror(errno));
    return false;
  }
  const char *nl = "\r\n";

  f << "/JOB" << nl
    << "//NAME " << job_name << nl
    << "//POS" << nl
    << "///NPOS " << num_poses << ",0,0,0,0,0" << nl
    << "///USER 7" << nl
    << "///TOOL 6" << nl
    << "///POSTYPE USER" << nl
    << "///RECTAN" << nl
    << "///RCONF 0,0,0,0,0,0,0,0" << nl;

  for (size_t i = 0; i < num_poses; ++i)
  {
    const float *p = &poses[i * 6];     // [x_mm, y_mm, z_mm, Rx_deg, Ry_deg, Rz_deg]
    const float x_mm = (p[0] ) - 5.0f;     // Global offset (matches writeJbi's -0.005 m)
    const float y_mm = (p[1] );
    const float z_mm = (p[2] );
    const float rx_deg = (p[3] );
    const float ry_deg = (p[4] );
    const float rz_deg = (p[5] );

    char line[128];
    std::snprintf(line, sizeof(line), "C%05zu=%.3f,%.3f,%.3f,%.4f,%.4f,%.4f", i,
                x_mm, y_mm, z_mm, rx_deg, ry_deg, rz_deg);
    f << line << nl;

    RCLCPP_INFO(LOGGER, "Pose Nr. %zu Position: x=%f, y=%f, z=%f\n"
                                  "Orientation: Rx=%f, Ry=%f, Rz=%f\n",
              i, x_mm, y_mm, z_mm, rx_deg, ry_deg, rz_deg);
  }

  const std::time_t now = std::time(nullptr);
  f << "//INST" << nl
    << "///DATE " << std::put_time(std::localtime(&now), "%Y/%m/%d %H:%M") << nl
    << "///ATTR SC,RW,RJ" << nl
    << "////FRAME USER 7" << nl
    << "///GROUP1 RB1" << nl
    << "NOP" << nl;

  for (size_t i = 0; i < num_poses; ++i)
  {
    char line[64];
    std::snprintf(line, sizeof(line), "MOVL C%05zu V=%.1f", i, speed_vl);
    f << line << nl;
  }
  f << "END" << nl;

  return static_cast<bool>(f);    // false if a write failed (disk full, permissions, ...)
}


// Check the Parameter File: Export your robot's parameters from the teach pendant.
//  Look for the ALL.PRM file. The system gear ratios and encoder factor mappings are stored within the S2C parameters
//  (typically in the S2C036 to S2C041 range).
// joints_rad: 6 values per point in S,L,U,R,B,T order
bool writeJbiJointFlatten(const std::string &path, const std::string &job_name,
                          const std::vector<float> &joints_rad, double speed_vj)
{
  if (joints_rad.size() % 6 != 0) {
    RCLCPP_ERROR(LOGGER, "writeJbiJointFlatten: size %zu is not a multiple of 6", joints_rad.size());
    return false;
  }
  const size_t num_points = joints_rad.size() / 6;

  std::ofstream f(path, std::ios::binary);
  if (!f) {
    RCLCPP_ERROR(LOGGER, "Cannot open '%s': %s", path.c_str(), std::strerror(errno));
    return false;
  }
  const char *nl = "\r\n";

  f << "/JOB" << nl
    << "//NAME " << job_name << nl
    << "//POS" << nl
    << "///NPOS " << num_points << ",0,0,0,0,0" << nl
    << "///TOOL 6" << nl
    << "///POSTYPE PULSE" << nl
    << "///PULSE" << nl;

  for (size_t i = 0; i < num_points; ++i)
  {
    char tag[16];
    std::snprintf(tag, sizeof(tag), "C%05zu=", i);
    f << tag;
    for (size_t j = 0; j < 6; ++j)
      f << std::lround(joints_rad[i * 6 + j] * pulses_per_rad[j]) << (j < 5 ? "," : "");
    f << nl;
  }

  const std::time_t now = std::time(nullptr);
  f << "//INST" << nl
    << "///DATE " << std::put_time(std::localtime(&now), "%Y/%m/%d %H:%M") << nl
    << "///ATTR SC,RW" << nl
    << "///GROUP1 RB1" << nl
    << "NOP" << nl;

  for (size_t i = 0; i < num_points; ++i)
  {
    char line[64];
    std::snprintf(line, sizeof(line), "MOVJ C%05zu VJ=%.2f", i, speed_vj);
    f << line << nl;
  }
  f << "END" << nl;

  return static_cast<bool>(f);
}

