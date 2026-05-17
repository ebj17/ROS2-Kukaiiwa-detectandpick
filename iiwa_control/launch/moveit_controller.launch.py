from launch import LaunchDescription
from launch.substitutions import Command, FindExecutable, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    description_package = 'iiwa_description'

    # URDF — same xacro args that iiwa_planning.launch.py passes to move_group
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

    # SRDF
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

    # Kinematics — this is what was missing; MoveGroupInterface needs it on its own node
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

    return LaunchDescription([moveit_controller_node])
