import os
import yaml
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch.conditions import IfCondition, UnlessCondition
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue
from launch.actions import ExecuteProcess
from ament_index_python.packages import get_package_share_directory
from moveit_configs_utils import MoveItConfigsBuilder
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():

    stage_arg = DeclareLaunchArgument("stage_nr", default_value="5")   # (2) first line in the function
    moveit_config = (
        MoveItConfigsBuilder("motoman_gp7", package_name=("yaskawa_gp7_moveit_config"))
        .robot_description(
            file_path="config/motoman_gp7.urdf.xacro",
        )
        .robot_description_semantic(file_path="config/motoman_gp7.srdf")
        .trajectory_execution(file_path="config/moveit_controllers.yaml")
        .planning_pipelines(
            pipelines=["ompl", "chomp", "pilz_industrial_motion_planner"]
        )
        .to_moveit_configs()
    )


    # ros2_control using FakeSystem as hardware
    ros2_controllers_path = os.path.join(
        get_package_share_directory("yaskawa_gp7_moveit_config"),
        "config",
        "ros2_controllers.yaml",
    )

    ros2_control_node = Node(
        package="controller_manager",
        executable="ros2_control_node",
        parameters=[ros2_controllers_path],
        remappings=[
            ("~/robot_description", "/robot_description"),
        ],
        output="both",
    )

    joint_state_broadcaster_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=[
            "joint_state_broadcaster",
            "--controller-manager",
            "/controller_manager",
        ],
    )

    gp7_controller_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["gp7_arm_controller", "-c", "/controller_manager"],
    )

    gripper_controller_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["gripper_controller", "-c", "/controller_manager"],
    )
      
    # Start the actual move_group node/action server
    move_group_node = Node(
        package="moveit_ros_move_group",
        executable="move_group",
        output="screen",
        parameters=[
            moveit_config.to_dict(),
            {"capabilities": "move_group/ExecuteTaskSolutionCapability"},
        ],
        arguments=["--ros-args", "--log-level", "info"],
    )


    ## Wiring Node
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
            {"stage_nr": ParameterValue(LaunchConfiguration("stage_nr"), value_type=int)},
        ],
    )

    ## OPC UA Server (bridges PLC/OPC UA clients to wiring_node's services)
    opcua_node = Node(
        package="opcua_server",
        executable="opcua_server",
        name="opcua_server",
        output="both",
    )

    stl_path_planner_node = Node(
        package="stl_path_planner",
        executable="stl_to_path_node",
        name="stl_path_planner",
        output="both",
    )

    # RViz
    tutorial_mode = LaunchConfiguration("rviz_tutorial")
    rviz_base = os.path.join(
        get_package_share_directory("yaskawa_gp7_moveit_config"), "config"

    )
    rviz_full_config = os.path.join(rviz_base, "moveit.rviz")

    rviz_node = Node(
        package="rviz2",
        executable="rviz2",
        name="rviz2",
        output="log",
        arguments=["-d", rviz_full_config],
        parameters=[
            moveit_config.robot_description,
            moveit_config.robot_description_semantic,
            moveit_config.planning_pipelines,
            moveit_config.robot_description_kinematics,
        ],

    )
    # Static TF
    static_tf_node = Node(
        package="tf2_ros",
        executable="static_transform_publisher",
        name="static_transform_publisher",
        output="log",
        arguments=["-0.87", "0.12", "0.32", "-1.5708", "0.0", "0.0", "world", "base_link"],
    )

    # Publish TF
    robot_state_publisher = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        name="robot_state_publisher",
        output="both",
        parameters=[moveit_config.robot_description],
    )


    return LaunchDescription(
        [   stage_arg,
            rviz_node,
            static_tf_node,
            robot_state_publisher,
            move_group_node,
            ros2_control_node,
            joint_state_broadcaster_spawner,
            gp7_controller_spawner,
            gripper_controller_spawner,
            wiring_node,
            opcua_node,
            stl_path_planner_node,
        ]
    )
