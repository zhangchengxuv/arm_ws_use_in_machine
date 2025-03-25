// 1.包含头文件
#include "rclcpp/rclcpp.hpp"
#include <std_msgs/msg/float32_multi_array.hpp>
#include <std_msgs/msg/int32.hpp>

int state;
// 3.自定义节点类；
class Endeffector : public rclcpp::Node
{
public:
    Endeffector() : Node("endeffector_node_cpp")
    {
        all_joint_sub = this->create_subscription<std_msgs::msg::Float32MultiArray>(
            "all_joint_angle", 10,
            std::bind(&Endeffector::jointangle_cb, this, std::placeholders::_1));
        state_sub = this->create_subscription<std_msgs::msg::Int32>(
            "joint_state", 10,
            std::bind(&Endeffector::state_cb, this, std::placeholders::_1));
        // 发送给joint程序
        angle_pub = this->create_publisher<std_msgs::msg::Int32>("joint4_p", 5);
    }

private:
    // 所有关节角度的订阅
    rclcpp::Subscription<std_msgs::msg::Float32MultiArray>::SharedPtr all_joint_sub;
    // 运动状态的订阅
    rclcpp::Subscription<std_msgs::msg::Int32>::SharedPtr state_sub;
    // 末端角度的发布
    rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr angle_pub;

    void state_cb(const std_msgs::msg::Int32::SharedPtr msg)
    {
        state = msg->data;
    }

    void jointangle_cb(const std_msgs::msg::Float32MultiArray::SharedPtr msg)
    {
        auto anglepub = std_msgs::msg::Int32();
        float joint1 = msg->data[0];
        float joint2 = msg->data[1];
        float joint3 = msg->data[2];
        float theta3 = 17;
        float theta1, theta2, angle; 
        if (std::abs(joint1) < 40)
        {
            state = 2;
        }

        switch (state)
        {
        case 0:
          
            theta1 = 180 - theta3 - joint2;
            theta2 = joint3 - theta1;
            angle = theta2;
            anglepub.data = angle;
            if (std::abs(joint1) > 40 && angle > 0)
            {
                angle_pub->publish(anglepub);
            }
            break;
        case 1:
           
            theta1 = 180 - theta3 - joint2;
            theta2 = joint3 - theta1;
            angle = 90 + theta2;
            anglepub.data = angle;
            if (std::abs(joint1) > 40 && angle > 0)
            {
                angle_pub->publish(anglepub);
            }
            break;

        case 3:
            anglepub.data = 0;
            angle_pub->publish(anglepub);
            break;

        default:
            break;
        }
    }
};

int main(int argc, char const *argv[])
{
    // 2.初始化ROS2客户端；
    rclcpp::init(argc, argv);
    // 4.调用spain函数，并传入节点对象指针；
    rclcpp::spin(std::make_shared<Endeffector>());
    // 5.资源释放
    rclcpp::shutdown();
    return 0;
}