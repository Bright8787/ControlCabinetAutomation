import os
import yaml
from launch import LaunchDescription
from launch_ros.actions import Node
from moveit_configs_utils import MoveItConfigsBuilder
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():

    moveit_config = (
        MoveItConfigsBuilder("motoman_gp7", package_name="yaskawa_gp7_moveit_config")
        .robot_description(file_path="config/motoman_gp7.urdf.xacro")
        .robot_description_semantic(file_path="config/motoman_gp7.srdf")
        .planning_pipelines(pipelines=["ompl"])
        .to_moveit_configs()
    )

    joint_limits_yaml = os.path.join(
        get_package_share_directory("yaskawa_gp7_moveit_config"),
        "config",
        "joint_limits.yaml",
    )
    with open(joint_limits_yaml, "r") as f:
        joint_limits = {"robot_description_planning": yaml.safe_load(f)}

    wiring_node = Node(
        package="wiring_node",
        executable="wiring_server",
        name="wiring_server",
        output="both",
        parameters=[
            moveit_config.robot_description,
            moveit_config.robot_description_semantic,
            moveit_config.robot_description_kinematics,
            moveit_config.planning_pipelines,
            joint_limits,
        ],
    )

    return LaunchDescription([
        wiring_node,
    ])