/*控制策略：
    如何避免干涉/碰撞？
    1、上升：上升速度（二号、三号、四号关节加快）、旋转速度慢（一号关节）；
    2、下降反之；
    3、当输入的 Z < 车身高度 时，适当（看实际情况）减小 Y轴 数值，拉开机械臂与车体距离；
    4、Y轴 调整策略：根据输入的 X 值判断，当过远时适当减小 y值；
    5、设置最小的x轴和最大的x轴，极端状况停止在最小处；

    如何设置路径？
    1、倒“U字”路径：
        确定左上，右上点，确定矩形边框，走矩形；


*/

// 1.包含头文件
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"
#include <std_msgs/msg/float32_multi_array.hpp>
#include <std_msgs/msg/int32.hpp>
#include <iostream>
#include <cmath> // 包含三角函数和常量
#include <mutex>

// 状态枚举
enum ArmState
{
    INITIALIZING, // 初始化状态
    ASCENDING,    // 上升阶段
    TRANSVERSING, // 横向移动
    DESCENDING    // 下降阶段
};

// 底座相对于车顶的长度
float car_high = 2000.0;
// 车宽
float car_width = 1500.0;
// 车身角与臂起始成的角度
float theta = 30.0 * (M_PI / 180.0f);
//
float target_z;

// 3.自定义节点类；
class Arm_Constyle : public rclcpp::Node
{
public:
    Arm_Constyle() : Node("arm_constyle_node_cpp"), current_state(INITIALIZING)
    {
        // 初始化控制指令订阅
        x_length_ = this->create_subscription<std_msgs::msg::Float32MultiArray>(
            "float_array_topic", 10,
            std::bind(&Arm_Constyle::todo_callback, this, std::placeholders::_1));
        // 合并坐标订阅（原三个订阅器合并为一个）
        sub_merged_pose_ = this->create_subscription<std_msgs::msg::Float32MultiArray>(
            "merged_pose_topic", 10,
            std::bind(&Arm_Constyle::merged_pose_callback, this, std::placeholders::_1));
        state_pub = this->create_publisher<std_msgs::msg::Int32>("joint_state", 5);
        // --向逆解程序发布坐标
        tar_x = this->create_publisher<std_msgs::msg::Float64>("x_goat", 5);
        tar_y = this->create_publisher<std_msgs::msg::Float64>("y_goat", 5);
        tar_z = this->create_publisher<std_msgs::msg::Float64>("z_goat", 5);
    }

private:
    ArmState current_state;
    std::mutex data_mutex_;
    // 正解得到的实时坐标值
    float real_time_x = 0.0f;
    float real_time_y = 0.0f;
    float real_time_z = 0.0f;
    float target_x = 0.0f;
    // 目标位置发布
    rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr tar_x;
    rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr tar_y;
    rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr tar_z;
    // 末端姿态确认
    rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr state_pub;
    // 订阅实时位置
    rclcpp::Subscription<std_msgs::msg::Float32MultiArray>::SharedPtr sub_merged_pose_;

    rclcpp::Subscription<std_msgs::msg::Float32MultiArray>::SharedPtr x_length_;
    // 实时坐标回调函数实现
    void merged_pose_callback(const std_msgs::msg::Float32MultiArray::SharedPtr msg)
    {
        // 数据校验
        if (msg->data.size() < 3)
        {
            RCLCPP_ERROR(this->get_logger(), "Invalid pose data size: %zu", msg->data.size());

            return;
        }

        // 同步更新坐标
        std::lock_guard<std::mutex> lock(data_mutex_);
        real_time_x = msg->data[0];
        real_time_y = msg->data[1];
        real_time_z = msg->data[2];
    }
    void todo_callback(const std_msgs::msg::Float32MultiArray::SharedPtr msg)
    {

        // 获取坐标快照
        float current_x, current_y, current_z;
        {
            std::lock_guard<std::mutex> lock(data_mutex_);
            current_x = real_time_x;
            current_y = real_time_y;
            current_z = real_time_z;
        }
        // 右侧距离
        float x_right = msg->data[0];
        // 左侧距离
        float x_left = msg->data[1];
        // 传来的高度
        float z_high = msg->data[2];

        // 判断y轴
        float x_min = std::min(x_right, -x_left);
        float target_y = x_min * std::sin(theta);

        if (current_x > 0)
        {
            target_x = x_right;
        }
        if (current_x < 0)
        {
            target_x = x_left;
        }

        auto tarv_x = std_msgs::msg::Float64();
        auto tarv_y = std_msgs::msg::Float64();
        auto tarv_z = std_msgs::msg::Float64();

        auto joint_state = std_msgs::msg::Int32();
        switch (current_state)
        {
        // 初始位置
        case INITIALIZING:
        {
            /* 初始化阶段：确定起始位置
            若此时x>0时从说明启动时在右侧，从开始，否则左侧开始 */
            if (current_x > 0)
            {
                target_x = x_right;
            }
            if (current_x < 0)
            {
                target_x = x_left;
            }
            // 发布目标

            if (target_x == 0)
            {
                return;
            }
            target_z = 0; // 起始位置
            tarv_x.data = target_x;
            tarv_y.data = target_y;
            tarv_z.data = target_z;
            tar_x->publish(tarv_x);
            tar_y->publish(tarv_y);
            tar_z->publish(tarv_z);
            // 末端关节状态
            joint_state.data = 1;
            state_pub->publish(joint_state);

            if (std::abs(current_x - target_x) < 10 &&
                std::abs(current_y - target_y) < 10 &&
                std::abs(current_z - target_z) < 10)
            {
                current_state = ASCENDING;
                // 已到达右下或左下
                RCLCPP_INFO(this->get_logger(), "到达初始位置......");
            }
            break;
        }
        // 平移
        case ASCENDING:
        {
            RCLCPP_INFO(this->get_logger(), "开始上升......");

            // 保持当前X轴，上升到安全高度
            if (current_x > 0)
            {
                target_x = x_right;
            }
            else
            {
                target_x = x_left;
            }
            // 发送右上或左上坐标
            target_z = z_high;
            tarv_x.data = target_x;
            tarv_y.data = target_y;
            tarv_z.data = target_z;
            tar_x->publish(tarv_x);
            tar_y->publish(tarv_y);
            tar_z->publish(tarv_z);
            // 末端关节状态
            joint_state.data = 0;
            state_pub->publish(joint_state);
            // 仅需判断高度是否到达
            if (std::abs(target_z - current_z) < 10) // 到达右上或左上
            {
                current_state = TRANSVERSING;
                RCLCPP_INFO(this->get_logger(), "到达预设高度......");
            }
            break;
        }

        case TRANSVERSING:
        {
            RCLCPP_INFO(this->get_logger(), "开始平移......");
            // std::cout << "target_x = " << target_x << std::endl;
            // 横向移动到对侧（形成倒U的顶部横移）

            if (target_x > 0) // 原目标在右侧，移动到左侧
            {
                target_x = x_left;
            }
            else // 原目标在左侧，移动到右侧
            {
                target_x = x_right;
            }
            // 发送左上或右上坐标
            // 注意：每次回调都会重新计算target_y，此处使用最新的x_min
            target_z = z_high;

            tarv_x.data = target_x;
            tarv_y.data = target_y; // target_y已根据新x_min更新
            tarv_z.data = target_z;
            tar_x->publish(tarv_x);
            tar_y->publish(tarv_y);
            tar_z->publish(tarv_z);
            // 末端关节状态
            joint_state.data = 1;
            state_pub->publish(joint_state);

            if (std::abs(target_x - current_x) < 10)
            {
                current_state = DESCENDING;
                RCLCPP_INFO(this->get_logger(), "到达对侧目标......");
            }
            break;
        }

        case DESCENDING:
        {
            RCLCPP_INFO(this->get_logger(), "开始下降......");
            // std::cout << "target_x2 = " << target_x << std::endl;
            // // // 保持当前X轴，下降到底部
            // std::cout << "target_x3 = " << target_x << std::endl;
            target_z = 0;

            tarv_x.data = target_x;
            tarv_y.data = target_y;
            tarv_z.data = target_z;
            tar_x->publish(tarv_x);
            tar_y->publish(tarv_y);
            tar_z->publish(tarv_z);

            if (std::abs(target_z - current_z) < 10)
            {
                current_state = INITIALIZING; // 完成循环
                RCLCPP_INFO(this->get_logger(), "回程开始......");
            }
            break;
        }
        }
    }
};

int main(int argc, char const *argv[])
{
    // 2.初始化ROS2客户端；
    rclcpp::init(argc, argv);
    // 4.调用spain函数，并传入节点对象指针；
    rclcpp::spin(std::make_shared<Arm_Constyle>());
    // 5.资源释放
    rclcpp::shutdown();
    return 0;
}