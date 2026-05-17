#include "rclcpp/rclcpp.hpp"
#include <moveit/move_group_interface/move_group_interface.h>
#include "geometry_msgs/msg/pose_stamped.hpp"
#include <thread>

class MoveitController : public rclcpp::Node
{
public:
    MoveitController() : Node("moveit_controller")
    {
        subscriber_ = this->create_subscription<geometry_msgs::msg::PoseStamped>("/detected_object_pose", 10,
        std::bind(&MoveitController::pose_callback, this, std::placeholders::_1)
        );
        //every subscriber needs callback
        //Here: Message arrives on /detectd_object_pose, pose_callback calls setPose(msg), setPose stores msg in starget_pose_ main() reads the trarget_pose_ and sends to MoveIty
    }

    //we need a function that recieves the PoseStamped message
    void setPose(const geometry_msgs::msg::PoseStamped &pose)
    {
    //geometry_msgs... is the type and &just says we need to take reference
        //Should store the pose in member variable called target_ose_
        //set flag pose_recieved_ to true so main() knows a pose arrived
        target_pose_ = pose;
        pose_received_ = true;
    }
    
    //define the variables used in the class' construction
    bool pose_received_ = false;
    geometry_msgs::msg::PoseStamped target_pose_;

private:
    //In the process, pose_callback works before setPose().
    void pose_callback(const geometry_msgs::msg::PoseStamped &pose)
    {
        setPose(pose);
    }

    // member variable pattern:
    // rclcpp::Subscription<MSG_TYPE>::SharedPtr  name_;
    // rclcpp::Publisher<MSG_TYPE>::SharedPtr     name_;
    // rclcpp::TimerBase::SharedPtr               name_;  (no type needed for timer)
    // SharedPtr keeps it alive as long as node lives — without it, destroyed after constructor
    // convention: callback functions first, member variables last inside private:
    rclcpp::Subscription<geometry_msgs::msg::PoseStamped>::SharedPtr subscriber_;
};

int main(int argc, char * argv[]){
    // rclcpp::init(argc, argv);
    // rclcpp::spin(std::make_shared<MoveitController>());
    // rclcpp::shutdown();
    // return 0;
    //BUT FOR MOVEIT IT CHANGES
    
    rclcpp::init(argc, argv);
    // create the node
    auto node = std::make_shared<MoveitController>();
     // spin in a separate thread so callbacks keep working
    // while MoveIt planning runs in main thread
    rclcpp::executors::SingleThreadedExecutor executor;
    executor.add_node(node);
    std::thread spin_thread([&executor]() { executor.spin(); });
    //Thread 1 (spin_thread): keeps receiving ROS2 messages, calls callbacks
    //Thread 2 (main thread): runs MoveIt planning code

     // create MoveGroupInterface — needs the node
    // "iiwa_arm" is the planning group name from the SRDF
    moveit::planning_interface::MoveGroupInterface move_group(node, "iiwa_arm");
    move_group.setPlannerId("PTP");
    move_group.setMaxVelocityScalingFactor(0.1);
    move_group.setMaxAccelerationScalingFactor(0.1);
    move_group.setPlanningTime(10.0);

    // wait for a pose then plan and execute
    while (rclcpp::ok())
    {
        if (node->pose_received_)  //checks if updates to internal variable of node
        {
            // set target pose
            move_group.setPoseTarget(node->target_pose_);
            
            // plan - type for plan object. initially empty 
            moveit::planning_interface::MoveGroupInterface::Plan plan;
            //move_group.plan(plan) calculates trajectory from current pos to target. returns success faior failure
            bool success = (move_group.plan(plan) == moveit::core::MoveItErrorCode::SUCCESS);
            
            if (success)
            {
                move_group.execute(plan);
            }
            
            node->pose_received_ = false;  // reset flag
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    spin_thread.join();  //when exit of while loop (ctrl C) , wait fro spin thread to finsih
    rclcpp::shutdown();
    return 0;
}