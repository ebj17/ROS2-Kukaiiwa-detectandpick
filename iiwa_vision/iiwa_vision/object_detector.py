import rclpy 
from rclpy.node import Node

#Node publushes two messages
#from PACKAGE.msg import MessageType
from geometry_msgs.msg import PoseStamped
from visualization_msgs.msg import Marker

class ObjectDetector(Node):
    def __init__(self):
        super().__init__("object_detector")

        # publisher
        #we invent this output /detected_object_pose
        self.pose_publisher_= self.create_publisher(PoseStamped, '/detected_object_pose', 10)

        # timer — fires every 1 second
        self.timer_ = self.create_timer(1.0, self.publish_pose)

        #visualization marker publisher
        #RVIZ convenction : /visualization_marker
        self.marker_publisher_ = self.create_publisher(Marker, '/visualization_marker',10)

        #self.publisher_ must be deferetiated for each output otherwise they overwrite each other
    
    def publish_pose(self):
        #hard coded pose of the red box
        msg = PoseStamped()           #geometry_msgs is the package not the message type
        msg.header.frame_id = "world"
        msg.pose.position.x = 0.5
        msg.pose.position.y = 0.4
        msg.pose.position.z = 0.15
        msg.pose.orientation.w = 1.0
        self.pose_publisher_.publish(msg)  # what method publishes a message?

        #marker
        marker = Marker()
        marker.header.frame_id = "world"
        marker.type = Marker.CUBE
        marker.action = Marker.ADD      #initializes in RVIZ
        marker.pose.position.x = 0.5
        marker.pose.position.y = 0.4
        marker.pose.position.z = 0.15
        marker.pose.orientation.w = 1.0
        #size of box
        marker.scale.x = 0.05 #m
        marker.scale.y = 0.05
        marker.scale.z = 0.05
        marker.color.r = 1.0   # full red
        marker.color.g = 0.0   # no green
        marker.color.b = 0.0   # no blue
        marker.color.a = 1.0   # fully opaque
        self.marker_publisher_.publish(marker)

def main(args=None):
        rclpy.init(args=args)
        node = ObjectDetector()
        rclpy.spin(node)
        rclpy.shutdown()

if __name__ == '__main__':
    main()