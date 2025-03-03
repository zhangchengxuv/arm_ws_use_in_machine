#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"
#include "std_msgs/msg/float64.hpp"
#include <geometry_msgs/msg/point.hpp>
#include <vector>

// 目标角度/位置
float target_j1 = 0.0, target_j2 = 0.0, target_j3 = 0.0;
// 实时角度/行程
float rt_j1 = 0.0, rt_j2 = 0.0, rt_j3 = 0.0;
//
float j1_cbdata = 0.0, j2_cbdata = 0.0, j3_cbdata = 0.0;
//
float j1_icbdata = 100.0, j2_icbdata = 100.0, j3_icbdata = 100.0;

class Arm_Control : public rclcpp::Node
{
public:
    Arm_Control() : Node("arm_control_node_cpp"),
                    current_target_x(0.0), // 初始化
                    current_target_y(0.0),
                    current_target_z(0.0)
    {
        // 创建发布方
        // --向逆解程序发布坐标
        this->tar_x = this->create_publisher<std_msgs::msg::Float64>("x_goat", 5);
        this->tar_y = this->create_publisher<std_msgs::msg::Float64>("y_goat", 5);
        this->tar_z = this->create_publisher<std_msgs::msg::Float64>("z_goat", 5);
        // 创建订阅方
        // 订阅来自编码器和 ADC的数据
        this->joint1_sub = this->create_subscription<std_msgs::msg::Int32>("joint1_p", 5, std::bind(&Arm_Control::j1_cb, this, std::placeholders::_1));
        this->joint2_sub = this->create_subscription<std_msgs::msg::Float64>("joint2_p", 5, std::bind(&Arm_Control::j2_cb, this, std::placeholders::_1));
        this->joint3_sub = this->create_subscription<std_msgs::msg::Float64>("joint3_p", 5, std::bind(&Arm_Control::j3_cb, this, std::placeholders::_1));
        // 订阅逆解求得的数据，角度、行程
        this->j1_sub = this->create_subscription<std_msgs::msg::Float64>("joint1_gp", 5, std::bind(&Arm_Control::j1_icb, this, std::placeholders::_1));
        this->j2_sub = this->create_subscription<std_msgs::msg::Float64>("joint2_gp", 5, std::bind(&Arm_Control::j2_icb, this, std::placeholders::_1));
        this->j3_sub = this->create_subscription<std_msgs::msg::Float64>("joint3_gp", 5, std::bind(&Arm_Control::j3_icb, this, std::placeholders::_1));
<<<<<<< HEAD
        // 订阅传来的x y z坐标
        this->subscription_ = create_subscription<geometry_msgs::msg::Point>("point_topic", 10, std::bind(&Arm_Control::point_callback, this, std::placeholders::_1));

        // 初始化目标序列（测试目标）
        target_sequence_.emplace_back(1770.0, 3066.0, 2516.0);  // 第一个目标
        target_sequence_.emplace_back(-1770, 3066.0, 2516.0);   // 第二个目标
        target_sequence_.emplace_back(-1770, 3066.0, 2516.0);   // 第二个目标
        target_sequence_.emplace_back(-1807.0, 3130.0, 1283.0); // 第三个目标
        target_sequence_.emplace_back(-1807.0, 3130.0, 1283.0); // 第三个目标
        // 显示目标序列
        RCLCPP_INFO(this->get_logger(), "目标序列长度: %zu", target_sequence_.size());
=======
>>>>>>> 487c7eba95ddf64a0bda4967cd7fa0a9d5c44bcc

        // 添加定时器（ms周期，按需调整）
        check_timer_ = this->create_wall_timer(std::chrono::milliseconds(100), std::bind(&Arm_Control::check_target_reached, this));
        check_timer_->cancel(); // 默认不启动

        // 启动第一个目标
        go_target();
    }

    void go_target()
    {
        if (current_target_index_ >= target_sequence_.size())
        {
            // 如果目标序列完成，停止定时器并输出
            RCLCPP_INFO(this->get_logger(), "到达目标序列的终点!");
            check_timer_->cancel(); // 停止定时器
            return;
        }
        // 获取当前目标
        auto target = target_sequence_[current_target_index_];
        current_target_x = std::get<0>(target);
        current_target_y = std::get<1>(target);
        current_target_z = std::get<2>(target);

        // 重置标志并启动定时器
        reset_flags();
        check_timer_->reset();

        // 当前目标信息
        RCLCPP_INFO(this->get_logger(), "发布新目标: x=%.3f, y=%.3f, z=%.3f", current_target_x, current_target_y, current_target_z);
    }

private:
    bool j1cb_updated = false;
    bool j2cb_updated = false;
    bool j3cb_updated = false;
    bool j1icb_updated = false;
    bool j2icb_updated = false;
    bool j3icb_updated = false;

    float current_target_x;
    float current_target_y;
    float current_target_z;
    rclcpp::TimerBase::SharedPtr check_timer_;

    // 目标位置发布
    rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr tar_x;
    rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr tar_y;
    rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr tar_z;

    // 一号编码器，二三号ADC的数据
    rclcpp::Subscription<std_msgs::msg::Int32>::SharedPtr joint1_sub;
    rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr joint2_sub;
    rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr joint3_sub;
    // 逆解求得的数据，角度、行程
    rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr j1_sub;
    rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr j2_sub;
    rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr j3_sub;
    // 来自其他程序的 x y z 坐标
    rclcpp::Subscription<geometry_msgs::msg::Point>::SharedPtr subscription_;
    std::vector<std::tuple<float, float, float>> target_sequence_; // 目标序列
    size_t current_target_index_ = 0;                              // 当前目标索引

    void j1_cb(const std_msgs::msg::Int32::SharedPtr j1_msg)
    {
        j1_cbdata = float(j1_msg->data);
        j1cb_updated = true;
    }
    void j2_cb(const std_msgs::msg::Float64::SharedPtr j2_msg)
    {
        j2_cbdata = j2_msg->data;
        j2cb_updated = true;
    }
    void j3_cb(const std_msgs::msg::Float64::SharedPtr j3_msg)
    {
        j3_cbdata = j3_msg->data;
        j3cb_updated = true;
    }
    void j1_icb(const std_msgs::msg::Float64::SharedPtr j1_imsg)
    {
        j1_icbdata = j1_imsg->data;
        j1icb_updated = true;
    }
    void j2_icb(const std_msgs::msg::Float64::SharedPtr j2_imsg)
    {
        j2_icbdata = j2_imsg->data;
        j2icb_updated = true;
    }
    void j3_icb(const std_msgs::msg::Float64::SharedPtr j3_imsg)
    {
        j3_icbdata = j3_imsg->data;
        j3icb_updated = true;
    }

    void check_target_reached()
    {
        // 获取坐标
        auto tarv_x = std_msgs::msg::Float64();
        auto tarv_y = std_msgs::msg::Float64();
        auto tarv_z = std_msgs::msg::Float64();
        tarv_x.data = current_target_x;
        tarv_y.data = current_target_y;
        tarv_z.data = current_target_z;
        // 发送坐标
        tar_x->publish(tarv_x);
        tar_y->publish(tarv_y);
        tar_z->publish(tarv_z);
        // 计算误差
        const float tolerance1 = 2;
        const float tolerance2 = 10;

        float error_j1 = std::abs(j1_cbdata - j1_icbdata);
        float error_j2 = std::abs(j2_cbdata - j2_icbdata);
        float error_j3 = std::abs(j3_cbdata - j3_icbdata);

        if (error_j1 <= tolerance1 && error_j2 <= tolerance2 && error_j3 <= tolerance2)
        {
            RCLCPP_INFO(this->get_logger(), "目标已到达!");
            // 停止定时器
            check_timer_->cancel();
            // 进入下一个目标
            current_target_index_++;
            if (current_target_index_ < target_sequence_.size())
            {
                go_target();
            }
            else
            {
                RCLCPP_INFO(this->get_logger(), "目标序列已完成!");
            }
        }
        else
        {
            RCLCPP_INFO_THROTTLE( // 节流输出避免刷屏
                this->get_logger(), *this->get_clock(), 1000,
                "未到达目标，当前误差: j1=%.3f, j2=%.3f, j3=%.3f",
                error_j1, error_j2, error_j3);
        }
        // 重置标志等待下次更新
        reset_flags();
    }
    void reset_flags()
    {
        j1cb_updated = false;
        j2cb_updated = false;
        j3cb_updated = false;
        j1icb_updated = false;
        j2icb_updated = false;
        j3icb_updated = false;
    }

    void point_callback(const geometry_msgs::msg::Point::SharedPtr msg)
    {
        RCLCPP_INFO_THROTTLE( // 节流输出避免刷屏
            this->get_logger(), *this->get_clock(), 1000,
            "接收到的点坐标: x=%.3f, y=%.3f, z=%.3f",
            msg->x, msg->y, msg->z);
        // 打印接收到的点坐标
        go_target();
    }
};

int main(int argc, char const *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<Arm_Control>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}