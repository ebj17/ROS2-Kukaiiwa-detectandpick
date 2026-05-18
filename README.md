# ROS2 Kuka iiwa — Vision-Guided Pick & Place

My first ROS2 project. A simulation of a Kuka iiwa 7-DoF robot arm that detects a target object and autonomously plans and executes a trajectory to reach it, built on ROS2 Humble.

## What it does

A Python vision node publishes the position of a red target box as a ROS2 pose message. A C++ controller node receives that pose, passes it to MoveIt 2, which runs inverse kinematics to figure out what joint angles are needed, plans a collision-free path using the Pilz PTP planner, and executes the trajectory on the arm. The whole thing runs in RViz as a simulation.

The box position is currently hardcoded in the vision node (x=0.5, y=0.4, z=0.15 in the world frame). In a real system this would come from a depth camera and OpenCV detection — the architecture is identical either way since the controller only cares about the topic, not where the data came from.

## Demo

![RViz arm reaching the target](docs/rviz_arm_target.png)

![PlotJuggler all 7 joint positions during trajectory execution](docs/plotjuggler_joints.png)

## System Architecture

object_detector.py publishes /detected_object_pose (geometry_msgs/PoseStamped) every second. moveit_controller.cpp subscribes to that topic, calls MoveGroupInterface.setPoseTarget() with the received pose, and sends it to the Pilz PTP planner which runs inverse kinematics to compute joint angles. The resulting trajectory is executed by iiwa_arm_controller running at 225Hz via ros2_control.

## Packages

### iiwa_control (C++)

- **joint_monitor.cpp** — my first subscriber node. Listens to /joint_states and prints all 7 joint positions using RCLCPP_INFO. Built to understand how subscribers, callbacks, and the ROS2 message system work.

- **trajectory_sender.cpp** — my first publisher node. Builds a JointTrajectory message manually, sets target joint angles in radians, and publishes to /iiwa_arm_controller/joint_trajectory.

- **moveit_controller.cpp** — the main node. Subscribes to the detected pose, spins MoveIt 2 in a separate thread so callbacks keep running, calls the Pilz PTP planner to compute a trajectory from current joint state to the target Cartesian pose, and executes it.

### iiwa_vision (Python)

- **object_detector.py** — publishes the target box pose on /detected_object_pose every second and draws a red cube marker in RViz via /visualization_marker. Currently hardcoded position — in a full system this would use OpenCV and a depth camera to detect the box and compute its 3D pose.

## What I learned building this

ROS2 fundamentals: how nodes communicate through topics using publishers and subscribers, the difference between message types and how to find the right one using ros2 topic info, how to read live data with ros2 topic echo before writing any code, and the colcon build system — package.xml for declaring dependencies, CMakeLists.txt for registering executables, setup.py for Python nodes.

C++ ROS2 patterns: writing subscriber and publisher nodes using rclcpp, how std::bind connects callbacks to subscribers, why member variables need SharedPtr to survive past the constructor, and why MoveIt 2 needs its own spin thread separate from the main planning loop.

Python ROS2: same pub/sub concepts but simpler syntax — self.create_publisher and self.create_timer. How setup.py entry points replace CMakeLists.txt add_executable.

Simulation stack: how ros2_control separates controller logic from hardware so the same code runs with fake hardware, Gazebo, or a real robot. How RViz uses /tf and /robot_description to draw the robot. How to add objects to a Gazebo SDF world file. PlotJuggler for streaming and visualising live joint telemetry.

MoveIt 2: planning groups defined in SRDF, Pilz Industrial Motion Planner for PTP motion, why MoveGroupInterface needs kinematics.yaml on its own node's parameter server rather than reading it from move_group, and the full planning flow — setPoseTarget, plan, check success, execute.

## Tech Stack

| Component | Tool |
|-----------|------|
| Robot | Kuka iiwa 7-DoF (ICube Robotics iiwa_ros2) |
| Motion Planning | MoveIt 2 + Pilz PTP planner |
| Control | ros2_control JointTrajectoryController @ 225Hz |
| Simulation | Gazebo Classic + fake hardware mode |
| Visualisation | RViz2 + PlotJuggler |
| C++ nodes | rclcpp (ROS2 Humble) |
| Python nodes | rclpy (ROS2 Humble) |
| OS | Ubuntu 22.04 WSL2 |

## Dependencies

    git clone https://github.com/ICube-Robotics/iiwa_ros2.git src/iiwa_ros2
    sudo apt install ros-humble-moveit ros-humble-ros2-control ros-humble-ros2-controllers ros-humble-gazebo-ros2-control ros-humble-plotjuggler-ros

## Build

    cd ~/ros2_ws
    rosdep install --from-paths src --ignore-src -r -y
    colcon build --symlink-install
    source install/setup.bash

## Run

    ros2 launch iiwa_control pick_and_place.launch.py

The launch file starts everything in order — simulation plus MoveIt move_group plus RViz, then the object detector immediately, then the MoveIt controller after a 15 second delay so move_group has time to fully initialise. After about 20 seconds the arm plans and moves toward the red cube in RViz.

Individual nodes:

    ros2 run iiwa_control joint_monitor
    ros2 run iiwa_control trajectory_sender
    ros2 run iiwa_vision object_detector

## Known limitations

The box position is hardcoded in object_detector.py. A real vision pipeline would subscribe to a depth camera topic and use OpenCV colour segmentation to detect the box and compute its 3D pose. The Gazebo GUI crashes on WSL2 due to GPU limitations so the physics server runs headless and everything is visualised in RViz. Miniconda conflicts with ROS2 Python on WSL2, fixed by adding export PATH=/usr/bin:$PATH after the conda block in .bashrc.

## Author

Einar Jensen — https://github.com/ebj17
