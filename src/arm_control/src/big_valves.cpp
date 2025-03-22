// 1.包含头文件
#include "rclcpp/rclcpp.hpp"
#include "serial/serial.h"
#include "std_msgs/msg/int32.hpp"

serial::Serial ros_ser;

// 开启 01 05 00 00 FF 00 8C 3A
uint8_t opendata[8] = {0x01, 0x05, 0x00, 0x00, 0xff, 0x00, 0x8c, 0x3a};
// 关闭
uint8_t closedata[8] = {0x01, 0x05, 0x00, 0x00, 0x00, 0x00, 0xcd, 0xca};

// 3.自定义节点类；
class Big_Valves : public rclcpp::Node
{
public:
    Big_Valves() : Node("big_valves_node_cpp")
    {
        this->state = this->create_subscription<std_msgs::msg::Int32>("big_valve_state", 10,
                                                                      std::bind(&Big_Valves::valveCallback,
                                                                                this, std::placeholders::_1));
    }

private:
    rclcpp::Subscription<std_msgs::msg::Int32>::SharedPtr state;
    int valve_state = 0; // 用于存储阀门状态的变量

    void valveCallback(const std_msgs::msg::Int32::SharedPtr state_msg)
    {
        valve_state = state_msg->data;
        switch (valve_state)
        {
        case 0:
            ros_ser.write(closedata, 8);
            break;

        case 1:
            ros_ser.write(opendata, 8);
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
    // 连接串口
    ros_ser.setPort("/dev/ttyUSB0");
    // 串口波特率
    ros_ser.setBaudrate(9600);
    serial::Timeout to = serial::Timeout::simpleTimeout(1000);
    ros_ser.setTimeout(to);
    try
    {
        ros_ser.open();
    }
    catch (serial::IOException &e)
    {
        std::cout << "unable to open" << std::endl;
        return -1;
    }
    if (ros_ser.isOpen())
    {
        std::cout << "-----open------" << std::endl;
    }
    else
    {
        return -1;
    }
    // 4.调用spain函数，并传入节点对象指针；
    rclcpp::spin(std::make_shared<Big_Valves>());
    // 5.资源释放
    rclcpp::shutdown();
    // 关闭串口
    ros_ser.write(closedata, 8);
    ros_ser.close();
    return 0;
}