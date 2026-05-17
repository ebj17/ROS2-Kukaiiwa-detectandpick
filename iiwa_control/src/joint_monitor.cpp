//initialize the tools needed
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joint_state.hpp"

//Create the node as a class
class JointMonitor : public rclcpp::Node
{
public:

    //constructors: runs once when node starts
    JointMonitor() : Node("joint_monitor")
    {
        //create subscriber here
        // - listens to "/joint_states"
        // - queue size 10 means: buffer up to 10 messages
        //- calls joint_callback when message arrives
        subscriber_ = this->create_subscription<sensor_msgs::msg::JointState>(
            "/joint_states",
            10,
            std::bind(&JointMonitor::joint_callback, this, std::placeholders::_1)
        );
    }

private:

  // STEP 4 — callback: runs every time a message arrives
  void joint_callback(const sensor_msgs::msg::JointState & msg)
  {
    // msg.name is a list of joint names
    // msg.position is a list of joint angles
    // loop through all joints and print them
    for (size_t i = 0; i < msg.name.size(); i++)
    {
      RCLCPP_INFO(this->get_logger(), "Joint %s: %f", msg.name[i].c_str(), msg.position[i]);
    }
  }

  // STEP 5 — store the subscriber as a member variable
  rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr subscriber_;
};

// STEP 6 — main function: starts ROS2 and keeps node alive
int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);           // start ROS2
  rclcpp::spin(std::make_shared<JointMonitor>());  // run node forever
  rclcpp::shutdown();                 // clean up when Ctrl+C
  return 0;
}