import rclpy
from rclpy.node import Node
import os 
from setuptools import find_packages, setup
from ament_index_python.packages import get_package_share_directory
from geometry_msgs.msg import PoseStamped
import numpy as np
from stl_path_planner.stl_to_path_helper import computePathFromSTL
from wiring_node.srv import MeshToPath

class stlToPath(Node):

    def __init__(self):
        super().__init__('convert_stl_to_path_service')
        self.mesh_dir = os.path.join(get_package_share_directory('stl_path_planner'), 'meshes_route')
        self.srv = self.create_service(MeshToPath, 'mesh_to_path', self.wire_path_callback)
        self.scale = 0.001
        self.step = 10
        self.get_logger().info('mesh_to_path service ready')

    def wire_path_callback(self, request, response):
        
        stl_path = os.path.join(self.mesh_dir, request.stl_file)
        if not os.path.isfile(stl_path):
            response.success = False
            response.message = f'STL file not found: {stl_path}'
            self.get_logger().error(response.message)
            return response

        try:
            rows = computePathFromSTL(stl_path, self.step)          # [idx, x, y, z]
            points = np.array([row[1:4] for row in rows], dtype=float)
            if len(points) < 2:
                raise ValueError(f'only {len(points)} waypoint(s) found')

            prev_y = None
            for p in points:
                ps = PoseStamped()
                ps.header.frame_id = 'cabinet_frame'
                ps.pose.position.x = float(p[0]) * self.scale
                ps.pose.position.y = float(p[1]) * self.scale
                ps.pose.position.z = float(p[2]) * self.scale
                ps.pose.orientation.w = 1.00
                response.path.append(ps)

            response.success = True
            response.message = f'{len(response.path)} poses generated'

        except Exception as e:  # noqa: BLE001
            response.path = []
            response.success = False
            response.message = f'path generation failed: {e}'
            self.get_logger().error(response.message)

        return response



def main(args=None):
    rclpy.init(args=args)
    stl_to_path_service = stlToPath()
    rclpy.spin(stl_to_path_service)
    rclpy.shutdown()

if __name__ == '__main__':
    main()