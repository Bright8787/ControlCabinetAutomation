#ifndef WIRING_ROUTER_HPP_
#define WIRING_ROUTER_HPP_

#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <Eigen/Geometry>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include <geometry_msgs/msg/point.hpp>
#include <visualization_msgs/msg/marker_array.hpp>

// An infinite straight wire-duct line through two points (origin + unit
// direction). It extends in both directions; there is no start or end.
struct WireDuctLine
{
  Eigen::ParametrizedLine<double, 3> line;
  std::string wireDuctChannel;
};

// A straight edge between two intersection points that lie on the same duct.
struct IntersectionEdge
{
  size_t from, to;             // ids of the two intersection nodes in the full graph
  Eigen::Vector3d start, end;  // their positions
  double length() const { return (end - start).norm(); }
};

// Result of findClosestEdge(): which edge is closest and where on it.
struct ClosestEdgeResult
{
  size_t edge_index;              // index into the edges vector
  Eigen::Vector3d closest_point;  // nearest point on that edge
  double distance;                // |query point - closest_point|
  double t;                       // position along the edge: 0 = start, 1 = end
};

enum class WireNodeType
{
  WireDuct,
  Intersection
};

struct WireGraphNode
{
  WireNodeType type;
  size_t duct;            // WireDuct: index into the lines vector (unused for Intersection)
  Eigen::Vector3d point;  // Intersection: where the ducts meet; WireDuct: line origin
};

// Duct nodes come first: node i (i < number of lines) is lines[i].
// Intersection nodes follow. Edges only connect a duct to an intersection
// that lies on it, so two crossing ducts A and B look like A -- X -- B.
struct WireGraph
{
  std::vector<WireGraphNode> nodes;
  std::vector<std::vector<size_t>> adjacency;  // adjacency[n] = node ids connected to node n
};
//////////////////////////////////////////////* *///////////////////////////////////////////////*
class WiringRouter : public rclcpp::Node
{

public:
  explicit WiringRouter(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  void init();

  static WireDuctLine createStraightLine(
      const Eigen::Vector3d & start,
      const Eigen::Vector3d & end,
      const std::string & wireDuctName);


  static bool intersectLines(const WireDuctLine & l1, const WireDuctLine & l2,
                             double tolerance, Eigen::Vector3d & point);


  static WireGraph buildAdjacencyList( const std::vector<WireDuctLine> & lines, double tolerance = 1e-3);

  // Edges between every pair of intersection points that lie on a common duct,
  // from buildAdjacencyList()'s result. One edge per pair.
  static std::vector<IntersectionEdge> searchForConnectedIntersectPoint(const WireGraph & graph);

  // Edge closest to `point` (point-to-segment distance). std::nullopt if `edges` is empty.
  static std::optional<ClosestEdgeResult> findClosestEdge(
      const Eigen::Vector3d & point, const std::vector<IntersectionEdge> & edges);

  // Draw the edges (green lines) and intersection points (red spheres) in RViz.
  void publishGraph(const std::vector<IntersectionEdge> & edges, const WireGraph & graph);
  void visualizeRoutingPath();
  // Move from `query` by `distance` along the line perpendicular to `edge`, toward the edge (in XY), at height z_offset.
  Eigen::Vector3d createPointWithDistanceFromVector( const IntersectionEdge &edge, const Eigen::Vector3d &closestPointOnEdge, const Eigen::Vector3d &query, double distance, double z_offset);

private:
  WireGraph systemWireDuctGraph;
  std::vector<WireDuctLine> wireDucts_;
  std::vector<IntersectionEdge> intersectionEdges_;

  rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr marker_array_pub_;
  rclcpp::TimerBase::SharedPtr marker_timer_;

};

#endif // WIRING_ROUTER_HPP_
