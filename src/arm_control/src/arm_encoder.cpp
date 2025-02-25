// 1.包含头文件
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"
#include <iostream>
#include <chrono>
#include <thread>
#include <iostream>
#include <cmath>
#include <stdio.h>
#include "cansend.h"
#include <fcntl.h>  // 新增头文件用于设置非阻塞

using namespace std::chrono_literals;
BYTE get_data[2] = {0x01, 0x00};
int encoder_id = 0x0000;
int joint_1data;

// 多线程
int ret;
int m_run0 = 1;
pthread_t threadid;

// 3.自定义节点类；
class Arm_Encoder : public rclcpp::Node
{
public:
    Arm_Encoder(int can_socket) : Node("arm_encoder_node_cpp"), can_socket_(can_socket)
    {
        // 关键修改1：设置socket为非阻塞模式
        int flags = fcntl(can_socket_, F_GETFL, 0);
        fcntl(can_socket_, F_SETFL, flags | O_NONBLOCK);

        std::this_thread::sleep_for(100ms);
        usleep(100000);
        std::cout << "已发送" << std::endl;
        joint1_pub = this->create_publisher<std_msgs::msg::Int32>("joint1_p", 5);
        ret = pthread_create(&threadid, NULL, &Arm_Encoder::receive_func, this);
    }

    ~Arm_Encoder()
    {
        // 关键修改2：添加线程终止机制
        pthread_cancel(threadid);  // 强制终止线程
        pthread_join(threadid, NULL);
    }

    void ReceiveData()
    {
        struct can_frame frame;
        struct sockaddr_can addr;
        socklen_t len = sizeof(addr);

        while (rclcpp::ok())  // 关键修改3：添加退出条件检查
        {
            int nbytes = recvfrom(can_socket_, &frame, sizeof(frame), 0,
                                (struct sockaddr *)&addr, &len);
            if(nbytes < 0) {
                if(errno == EAGAIN) {  // 非阻塞模式无数据
                    std::this_thread::sleep_for(10ms);
                    continue;
                }
                break;
            }

            // 原有数据处理逻辑保持不变
            if(frame.can_id == 0x181) {
                std::cout << "RX ID:0x" << std::hex << frame.can_id << std::endl;
                for(int i=0; i<frame.can_dlc; i++) {
                    std::cout << " data:" << std::hex << (int)frame.data[i];
                }
                std::cout << std::endl;
            }
        }
    }

private:
    int can_socket_;  // 关键修改4：将socket存储为成员变量
    rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr joint1_pub;

    static void* receive_func(void* param)
    {
        Arm_Encoder* encoder = static_cast<Arm_Encoder*>(param);
        encoder->ReceiveData();
        return nullptr;
    }
};

int main(int argc, char const *argv[])
{
    rclcpp::init(argc, argv);
    int can1 = init_can("can1");
    // 关键修改5：传递socket到节点
    rclcpp::spin(std::make_shared<Arm_Encoder>(can1));
    rclcpp::shutdown();
    close(can1);
    return 0;
}