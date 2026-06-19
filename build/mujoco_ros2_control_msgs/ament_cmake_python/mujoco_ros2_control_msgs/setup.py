from setuptools import find_packages
from setuptools import setup

setup(
    name='mujoco_ros2_control_msgs',
    version='0.0.3',
    packages=find_packages(
        include=('mujoco_ros2_control_msgs', 'mujoco_ros2_control_msgs.*')),
)
