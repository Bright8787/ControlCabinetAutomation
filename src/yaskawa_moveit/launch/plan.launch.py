from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from moveit_configs_utils import MoveItConfigsBuilder


def generate_launch_description():

    # Launch argument
    use_sim_time_arg = DeclareLaunchArgument(
        "use_sim_time",
        default_value="true",
        description="Use simulation time",
    )

    moveit_config = (
        MoveItConfigsBuilder("motoman_gp8", package_name="yaskawa_gp8_moveit_config")
        .robot_description(file_path="config/motoman_gp8.urdf.xacro")
        .robot_description_semantic(file_path="config/motoman_gp8.srdf")
        .to_moveit_configs()
    )

    yaskawa_task_node = Node(
        package="yaskawa_moveit",
        executable="yaskawa_task",
        name="yaskawa_task",
        output="both",
        parameters=[
            moveit_config.robot_description,
            moveit_config.robot_description_semantic,
            moveit_config.robot_description_kinematics,
        ],
    )

    return LaunchDescription([
        use_sim_time_arg,
        yaskawa_task_node,
    ])