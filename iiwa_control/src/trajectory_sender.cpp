//1)INCLUDES
//Specify the includes needed: rclcpp & for this node -> its specific message:
//message: trajectory_msgs/msg/...

//from ros2 topic info /trajectory_msgs : / Joint_Trajectory 

#include "rclcpp/rclcpp.hpp"
//but right the camel_case_type in lowercase
#include "trajectory_msgs/msg/joint_trajectory.hpp"

//2)CLASS DEFINITION
//the difference between this and joint_monitor.cpp is that this is Sending data and the other was subscribing to it

//always like this to inherent ROS2 functionalities
class TrajectorySender : public rclcpp::Node{

//public means the constructor can be called in main (outside the class). If private, on|Ros2 would have to call it internmally as functionality
public:
    //constructor - name must match class exactly
    TrajectorySender() : Node("trajecotry_sender")
    {
        //publisher_ = this->create_publisher<___MSG_TYPE___>("___TOPIC___", 10);
        publisher_ = this->create_publisher<trajectory_msgs::msg::JointTrajectory>("/iiwa_arm_controller/joint_trajectory", 10);
        //should match what ros2 topic info showed
        
        //Timer so that the controller has time to respond and be ready
        timer_ = this->create_wall_timer(           //this-> means access within current node , create_wall_timer is the function from rclcpp
            std::chrono::seconds(2),                //std::chrono is a standard c++ library
            std::bind(&TrajectorySender::send_trajectory, this)
        );
        //TrajectorySender::send_trajectory — the full name of the function. In C++ you must specify the class name to identify which send_trajectory you mean, because multiple classes could have a function with the same name.
        //& — gets the memory address of that function. In C++, to pass a function as an argument to another function, you need its address, not its value. Think of it like giving someone your home address instead of bringing your whole house.
        //this within the bind specifies the method send_trajceotry belonging to TrajectorySender is applied to this node
        //bind : Packages the function address and the object together into one callable unit that the timer can store and call later.
            //In plain terms: "when the timer fires, call the function at this address, on this specific object."
    
        //Subscriber callback receives a message → needs std::placeholders::_1
        //Timer callback receives nothing        → no placeholder needed
    }
private:
    //contains the send_trajectory() function adn member variables (publisher_ and timer_)

    // publisher member variable pattern:
    rclcpp::Publisher<trajectory_msgs::msg::JointTrajectory>::SharedPtr publisher_;

    // timer member variable pattern:
    rclcpp::TimerBase::SharedPtr timer_;

    void send_trajectory()
    {
        //Remember JointTrajectory struct: 7 joint_names, points[] of waypoints each with positions[radians] and time_from_sytart[when to reach point]
        //create a Jointrajectory message obj: TYPE:trajectory_msgs::msg::JointTrajectory then NAME: msg
        trajectory_msgs::msg::JointTrajectory msg;
        //this message contains the info i need to send to the robot 
        //joint names must match the structure shown with ros2 topic echo /joint_states
        msg.joint_names = {"joint_a1", "joint_a2", "joint_a3", "joint_a4", "joint_a5", "joint_a6", "joint_a7"};
        //Movement to a specific point will be tested
        trajectory_msgs::msg::JointTrajectoryPoint point;
        point.positions = {0.5, -1.2, 0.3, 1.5, -0.5, 0.8, 0.0};

        // step 5 - set time to reach position
        point.time_from_start = rclcpp::Duration::from_seconds(3.0);

        // ****step 6 - add point to message
        msg.points.push_back(point);

        // step 7 - publish
        publisher_->publish(msg);

        // step 8 - cancel timer so it only fires once
        timer_->cancel();
    }
};

int main(int argc, char * argv[]){
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<TrajectorySender>());
    rclcpp::shutdown();
    return 0;
}
