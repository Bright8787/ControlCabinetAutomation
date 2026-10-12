#include "wiring_node/wiring_router.hpp"
#include <visualization_msgs/msg/marker_array.hpp>
#include <Eigen/Geometry>
#include <Eigen/Dense>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
#include <moveit_visual_tools/moveit_visual_tools.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>

WiringRouter::WiringRouter(const rclcpp::NodeOptions &options)
    : Node("wiring_router", options)
{

    marker_array_pub_ = create_publisher<visualization_msgs::msg::MarkerArray>("wire_graph", 10);

    RCLCPP_INFO(this->get_logger(), "WiringServer Router.");

}

void WiringRouter::init()
{

  wireDucts_ = {
    createStraightLine({ -0.5,   0.4, 0.5}, { 0.6, 0.4, 0.5}, "H1"),  // horizontal, z = 0.4
    createStraightLine({ 0.5 ,  -0.4, 0.5}, { 0.6, -0.4 ,0.5 }, "H2"),  // horizontal, z = 0.8
    createStraightLine({ 0.6 ,   0.4, 0.5}, { 0.6, -0.4 ,0.5 }, "V1"), // vertical,   y = -0.2
    createStraightLine({ -0.5,  -0.3, 0.5}, { -0.5, 0.3 ,0.5 }, "V2"), // vertical,   y =  0.0
  };

  systemWireDuctGraph = buildAdjacencyList(wireDucts_);
  intersectionEdges_ = searchForConnectedIntersectPoint(systemWireDuctGraph);

  RCLCPP_INFO(get_logger(), "%zu wire ducts -> %zu graph nodes, %zu intersection edges",
              wireDucts_.size(), systemWireDuctGraph.nodes.size(), intersectionEdges_.size());

  const Eigen::Vector3d query(0.5, 0.1, 0.3);
  if (auto closest = findClosestEdge(query, intersectionEdges_))
  {
    RCLCPP_INFO(get_logger(), "Closest edge to (%.2f, %.2f, %.2f): #%zu, distance %.3f m, at (%.3f, %.3f, %.3f)",
                query.x(), query.y(), query.z(), closest->edge_index, closest->distance,
                closest->closest_point.x(), closest->closest_point.y(), closest->closest_point.z());
  }
  // Republish periodically so RViz shows the graph even if it subscribes later.
  marker_timer_ = create_wall_timer(std::chrono::seconds(1), [this]() {
    publishGraph(intersectionEdges_, systemWireDuctGraph);
  });
}

WireDuctLine WiringRouter::createStraightLine(
    const Eigen::Vector3d &start,
    const Eigen::Vector3d &end, const std::string &wireDuctName)
{

  if ((end - start).norm() < 1e-12)
  {
    return {Eigen::ParametrizedLine<double, 3>(start, Eigen::Vector3d::UnitX()), wireDuctName};
  }
  return {Eigen::ParametrizedLine<double, 3>::Through(start, end), wireDuctName};
}

bool WiringRouter::intersectLines(const WireDuctLine &l1, const WireDuctLine &l2,
                                  double tolerance, Eigen::Vector3d &point)
{

  const Eigen::Vector3d &p1 = l1.line.origin();
  const Eigen::Vector3d &p2 = l2.line.origin();
  const Eigen::Vector3d &d1 = l1.line.direction();
  const Eigen::Vector3d &d2 = l2.line.direction();
  const Eigen::Vector3d r = p1 - p2;

  const double b = d1.dot(d2); // Check if both lines are parallel
  const double denom = 1.0 - b * b;  
  if (denom < 1e-12)
  {
    return false;  // parallel or coincident: no single intersection point
  }

  const double c = d1.dot(r);
  const double f = d2.dot(r);
  // Solve for t of L1 and s of L2 
  const double s = (b * f - c) / denom;
  const double t = (f - b * c) / denom;

  const Eigen::Vector3d c1 = p1 + s * d1;
  const Eigen::Vector3d c2 = p2 + t * d2;
  if ((c1 - c2).norm() > tolerance)
  {
    return false;  // skew lines that miss each other
  }
  point = 0.5 * (c1 + c2); // Skewed line not miss each other
  return true;
}

WireGraph WiringRouter::buildAdjacencyList(
    const std::vector<WireDuctLine> &lines, double tolerance)
{
  WireGraph graph;

  // Duct nodes first, so duct node id == line index.
  for (size_t i = 0; i < lines.size(); ++i)
  {
    graph.nodes.push_back({WireNodeType::WireDuct, i, lines[i].line.origin()});
  }
  graph.adjacency.resize(lines.size());


  auto connect = [](WireGraph &graph, size_t a, size_t b) {
    auto &neighbours = graph.adjacency[a];
    if (std::find(neighbours.begin(), neighbours.end(), b) == neighbours.end())
    {
      neighbours.push_back(b);
      graph.adjacency[b].push_back(a);
    }
  };
  
  // Add Intersected point as a node
  // Reuse an existing intersection node within `tolerance` of `point`, so a
  // junction of 3+ ducts is one node instead of one per duct pair.
  auto findOrAddIntersection = [&lines, tolerance](WireGraph &graph ,const Eigen::Vector3d &point) {
    for (size_t n = lines.size(); n < graph.nodes.size(); ++n)
    {
      if ((graph.nodes[n].point - point).norm() <= tolerance)
      {
        return n; // In case the point already exist in the graph
      }
    }
    graph.nodes.push_back({WireNodeType::Intersection, 0, point});
    graph.adjacency.emplace_back();
    return graph.nodes.size() - 1;
  };


  for (size_t i = 0; i < lines.size(); ++i)
  {
    for (size_t j = i + 1; j < lines.size(); ++j)
    {
      Eigen::Vector3d point;
      if (intersectLines(lines[i], lines[j], tolerance, point))
      {
        const size_t x = findOrAddIntersection(graph,point);
        connect(graph, i, x);
        connect(graph, j, x);
      }
    }
  }

  return graph;
}
std::vector<IntersectionEdge> WiringRouter::searchForConnectedIntersectPoint(const WireGraph &graph)
{
  // Intersection node ids in the full graph, and the ducts each one lies on.
  std::vector<size_t> ids;
  for (size_t n = 0; n < graph.nodes.size(); ++n)
  {
    if (graph.nodes[n].type == WireNodeType::Intersection)
    {
      ids.push_back(n);
    }
  }

  std::vector<IntersectionEdge> edges;
  for (size_t a = 0; a < ids.size(); ++a)
  {
    for (size_t b = a + 1; b < ids.size(); ++b)
    {
      const auto &ducts_x = graph.adjacency[ids[a]];
      const auto &ducts_y = graph.adjacency[ids[b]];
      for (size_t wireDuct : ducts_x)
      {
        if (std::find(ducts_y.begin(), ducts_y.end(), wireDuct) != ducts_y.end())
        {
          edges.push_back({ids[a], ids[b], graph.nodes[ids[a]].point, graph.nodes[ids[b]].point});
          break;  // two points share at most one duct; one edge per pair
        }
      }
    }
  }
  return edges;
}

std::optional<ClosestEdgeResult> WiringRouter::findClosestEdge(
    const Eigen::Vector3d &point, const std::vector<IntersectionEdge> &edges)
{
  std::optional<ClosestEdgeResult> best;

  for (size_t i = 0; i < edges.size(); ++i)
  {
    const Eigen::Vector3d ab = edges[i].end - edges[i].start;
    const double len2 = ab.squaredNorm();

    // Project the point onto the edge's line, then clamp to [0, 1] so the
    // result stays between start and end (a segment, not an infinite line).
    double t = 0.0;
    if (len2 > 1e-24)  // zero-length edge: closest point is just start
    {
      t = std::clamp((point - edges[i].start).dot(ab) / len2, 0.0, 1.0);
    }
    const Eigen::Vector3d closest = edges[i].start + t * ab;
    const double distance = (point - closest).norm();

    if (!best || distance < best->distance)
    {
      best = ClosestEdgeResult{i, closest, distance, t};
    }
  }
  return best;
}

Eigen::Vector3d WiringRouter::createPointWithDistanceFromVector(
    const IntersectionEdge &edge, const Eigen::Vector3d &closestPointOnEdge, const Eigen::Vector3d &query, double distance, double z_offset)
{
  // Unit vector at 90 degrees to the edge, in the XY plane
  const Eigen::Vector3d edge_dir = (edge.end - edge.start).normalized();
  Eigen::Vector3d perp = Eigen::Vector3d::UnitZ().cross(edge_dir);

  // Point it from the query toward the edge choose perpendicular side
  if (perp.dot(query - closestPointOnEdge ) < 0.0)
  {
    perp = -perp;
  }

  Eigen::Vector3d result = closestPointOnEdge + distance * perp;
  result.z() = z_offset;
  return result;
}

// Eigen::Vector3d WiringRouter::createConnectionPoint(
//     const IntersectionEdge &edge, const Eigen::Vector3d &closestPointOnEdge, const Eigen::Vector3d &query, double distance, double z_offset)
// {
//   // Unit vector at 90 degrees to the edge, in the XY plane
//   const Eigen::Vector3d edge_dir = (edge.end - edge.start).normalized();
//   Eigen::Vector3d perp = Eigen::Vector3d::UnitZ().cross(edge_dir);

//   // Point it from the query toward the edge choose perpendicular side
//   if (perp.dot(query - closestPointOnEdge ) < 0.0)
//   {
//     perp = -perp;
//   }

//   Eigen::Vector3d result = closestPointOnEdge + distance * perp;
//   result.z() = z_offset;
  
//   const Eigen::Vector3d result_z_offset = result.z() - query.z() ;
  

//   return result;
// }

void WiringRouter::publishGraph(const std::vector<IntersectionEdge> &edges, const WireGraph &graph)
{
  visualization_msgs::msg::MarkerArray array;
  // Clear markers from the previous publish (e.g. if there are fewer ducts now)
  visualization_msgs::msg::Marker clear;
  clear.action = visualization_msgs::msg::Marker::DELETEALL;
  array.markers.push_back(clear);

  auto toPoint = [](const Eigen::Vector3d &v) {
    geometry_msgs::msg::Point p;
    p.x = v.x(); p.y = v.y(); p.z = v.z();
    return p;
  };

  // One marker per edge, so each can have its own id/color
  for (size_t i = 0; i < edges.size(); ++i)
  {
    visualization_msgs::msg::Marker m;
    m.header.frame_id = "world";
    m.header.stamp = now();
    m.ns = "edges";
    m.id = static_cast<int>(i);              // unique per (ns, id)
    m.type = visualization_msgs::msg::Marker::LINE_LIST; // 5
    m.action = visualization_msgs::msg::Marker::ADD;
    m.pose.orientation.w = 1.0;
    m.scale.x = 0.005;
    m.color.g = 1.0; m.color.a = 1.0;
    m.points = {toPoint(edges[i].start), toPoint(edges[i].end)};
    array.markers.push_back(m);
  }
  // Test space
  const Eigen::Vector3d query(0.5, 0.3, 0.2);
  auto closest = findClosestEdge(query, intersectionEdges_);
  Eigen::Vector3d test_point =  createPointWithDistanceFromVector(edges[closest->edge_index],  closest->closest_point, query, 0.1, 0.5);
  visualization_msgs::msg::Marker m;
  m.header.frame_id = "world";
  m.header.stamp = now();
  m.ns = "edges";
  m.id = static_cast<int>(edges.size());              // unique per (ns, id)
  m.type = visualization_msgs::msg::Marker::LINE_LIST; // 5
  m.action = visualization_msgs::msg::Marker::ADD;
  m.pose.orientation.w = 1.0;
  m.scale.x = 0.005;
  m.color.g = 1.0; m.color.a = 1.0;
  m.points = {toPoint({closest->closest_point.x() , closest->closest_point.y(), closest->closest_point.z()}), toPoint(test_point)};
  array.markers.push_back(m);

  const Eigen::Vector3d test_point_z_offset(test_point.x(), test_point.y(), query.z());

  // All intersections in one SPHERE_LIST marker
  visualization_msgs::msg::Marker spheres;
  spheres.header.frame_id = "world";
  spheres.header.stamp = now();
  spheres.ns = "intersections";
  spheres.id = 0;
  spheres.type = visualization_msgs::msg::Marker::SPHERE_LIST;
  spheres.action = visualization_msgs::msg::Marker::ADD;
  spheres.pose.orientation.w = 1.0;
  spheres.scale.x = spheres.scale.y = spheres.scale.z = 0.02;   // sphere diameter
  spheres.color.r = 1.0; spheres.color.a = 1.0;
  for (const auto &node : graph.nodes)
    if (node.type == WireNodeType::Intersection)
      spheres.points.push_back(toPoint(node.point));

  spheres.points.push_back(toPoint(test_point));
  spheres.points.push_back(toPoint(test_point_z_offset));
  spheres.points.push_back(toPoint(query));
  array.markers.push_back(spheres);

  marker_array_pub_->publish(array);
}

void WiringRouter::visualizeRoutingPath(){



}

int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);

  rclcpp::NodeOptions options;
  options.automatically_declare_parameters_from_overrides(true);
  auto node = std::make_shared<WiringRouter>(options);

  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(node);
  std::thread spin_thread([&executor]() { executor.spin(); });

  node->init();

  spin_thread.join();
  rclcpp::shutdown();
  return 0;
}
