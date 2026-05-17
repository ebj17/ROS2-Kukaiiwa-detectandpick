from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, TimerAction
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import Command, FindExecutable, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    description_package = 'iiwa_description'

    # 1. Simulation + move_group
    iiwa_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([
            FindPackageShare('iiwa_bringup'), '/launch/iiwa.launch.py'
        ]),
        launch_arguments={
            'use_fake_hardware': 'true',
            'use_planning': 'true',
        }.items(),
    )

    # 2. Object detection
    object_detector_node = Node(
        package='iiwa_vision',
        executable='object_detector',
        output='screen',
    )

    # 3. MoveIt controller — delayed 15s to let move_group fully start
    robot_description_content = Command(
        [
            PathJoinSubstitution([FindExecutable(name='xacro')]),
            ' ',
            PathJoinSubstitution(
                [FindPackageShare(description_package), 'config', 'iiwa.config.xacro']
            ),
            ' prefix:="" base_frame_file:=base_frame.yaml'
            ' description_package:=', description_package,
            ' namespace:=/',
        ]
    )
    robot_description = {'robot_description': robot_description_content}

    robot_description_semantic_content = Command(
        [
            PathJoinSubstitution([FindExecutable(name='xacro')]),
            ' ',
            PathJoinSubstitution(
                [FindPackageShare(description_package), 'srdf', 'iiwa.srdf.xacro']
            ),
            ' name:=iiwa prefix:=""'
            ' description_package:=', description_package,
        ]
    )
    robot_description_semantic = {
        'robot_description_semantic': robot_description_semantic_content
    }

    robot_description_kinematics = PathJoinSubstitution(
        [FindPackageShare(description_package), 'moveit2', 'kinematics.yaml']
    )

    moveit_controller_node = Node(
        package='iiwa_control',
        executable='moveit_controller',
        output='screen',
        parameters=[
            robot_description,
            robot_description_semantic,
            robot_description_kinematics,
        ],
    )

    return LaunchDescription([
        iiwa_launch,
        object_detector_node,
        TimerAction(period=15.0, actions=[moveit_controller_node]),
    ])
