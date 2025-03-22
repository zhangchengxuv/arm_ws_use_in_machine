// #include "rclcpp/rclcpp.hpp"
// #include "std_msgs/msg/int32.hpp"
// #include "std_msgs/msg/float64.hpp"

// class TestArm : public rclcpp::Node
// {
// public:
//     TestArm() : Node("test_arm_node_cpp")
//     {
//         // 创建发布方
//         joint1_pub = this->create_publisher<std_msgs::msg::Int32>("joint1_p", 10);
//         joint2_pub = this->create_publisher<std_msgs::msg::Float64>("joint2_p", 10);
//         joint3_pub = this->create_publisher<std_msgs::msg::Float64>("joint3_p", 10);

//         temp1_pub = this->create_publisher<std_msgs::msg::Float64>("joint1_gp_", 10);
//         temp2_pub = this->create_publisher<std_msgs::msg::Float64>("joint2_gp_", 10);
//         temp3_pub = this->create_publisher<std_msgs::msg::Float64>("joint3_gp_", 10);

//         // 创建定时器，用于逐步更新关节数据
//         timer = this->create_wall_timer(std::chrono::milliseconds(100), std::bind(&TestArm::update_joint_data, this));
//     }

// private:
//     rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr joint1_pub;
//     rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr joint2_pub;
//     rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr joint3_pub;

//     rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr temp1_pub;
//     rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr temp2_pub;
//     rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr temp3_pub;

//     rclcpp::TimerBase::SharedPtr timer;

//     float target_j1 = 100.0;  // 固定目标值
//     float target_j2 =  30.0;//目标值
//     float target_j3 =  30.0;//目标值

//     int current_j1 = 0;       // 当前值，逐步增加
//     float current_j2 = 0.0;   // 当前值，逐步增加
//     float current_j3 = 0.0;   // 当前值，逐步增加

//     int step_j1 =  1;   // 步长
//     float step_j2 = 1.1;      // 步长
//     float step_j3 = 1.1;      // 步长

//     void update_joint_data()
//     {
//         // 更新关节数据，逐步接近目标值
//         if (current_j1 < target_j1)
//             current_j1 += step_j1;
//         if (current_j2 < target_j2)
//             current_j2 += step_j2;
//         if (current_j3 < target_j3)
//             current_j3 += step_j3;

//         // 发布关节数据
//         auto msg_j1 = std_msgs::msg::Int32();
//         auto msg_j2 = std_msgs::msg::Float64();
//         auto msg_j3 = std_msgs::msg::Float64();

//         msg_j1.data = current_j1;
//         msg_j2.data = current_j2;
//         msg_j3.data = current_j3;

//         joint1_pub->publish(msg_j1);
//         joint2_pub->publish(msg_j2);
//         joint3_pub->publish(msg_j3);

//         // 发布固定的目标值
//         auto msg_temp1 = std_msgs::msg::Float64();
//         auto msg_temp2 = std_msgs::msg::Float64();
//         auto msg_temp3 = std_msgs::msg::Float64();

//         msg_temp1.data = target_j1;
//         msg_temp2.data = target_j2;
//         msg_temp3.data = target_j3;

//         temp1_pub->publish(msg_temp1);
//         temp2_pub->publish(msg_temp2);
//         temp3_pub->publish(msg_temp3);

//         // 打印当前值
//         RCLCPP_INFO(this->get_logger(), "当前关节数据: j1=%d, j2=%.2f, j3=%.2f", current_j1, current_j2, current_j3);
//     }
// };

// int main(int argc, char const *argv[])
// {
//     rclcpp::init(argc, argv);
//     auto node = std::make_shared<TestArm>();
//     rclcpp::spin(node);
//     rclcpp::shutdown();
//     return 0;
// }

//
// 1.包含头文件
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include <mutex>

using namespace std::chrono_literals;

// 3.自定义节点类；
class Mynode : public rclcpp::Node
{
public:
    Mynode() : Node("mynode_node_cpp")
    {
        // 创建两个可重入回调组（用于订阅和发布）
        sub_callback_group_ = create_callback_group(rclcpp::CallbackGroupType::Reentrant);
        options_sub.callback_group = sub_callback_group_;
        pub_callback_group_ = create_callback_group(rclcpp::CallbackGroupType::Reentrant);

        // sub_test_ = this->create_wall_timer(1s, std::bind(&Mynode::cb_1, this), pub_callback_group_);
        // sub_test_2_ = this->create_wall_timer(1s, std::bind(&Mynode::cb_2, this), pub_callback_group_);

        // 初始化发布者（定时器触发）
        init_publisher();
        // 初始化订阅者
        init_subscriber();
    }

private:
    void init_publisher()
    {
        // 创建发布者，默认不指定回调组（与定时器无关）
        publisher_ = create_publisher<std_msgs::msg::String>("topic", 10);
        // 创建定时器，绑定到 pub_callback_group_
        pub_timer_ = create_wall_timer(
            1s, // 1秒周期
            [this]()
            {
                // 定时器回调：发布消息
                auto msg = std_msgs::msg::String();
                msg.data = "Hello from publisher! Count: " + std::to_string(pub_count_++);

                {
                    std::lock_guard<std::mutex> lock(pub_mutex_);
                    publisher_->publish(msg);
                    RCLCPP_INFO(get_logger(), "Published: %s", msg.data.c_str());
                }

                // 模拟耗时操作（例如数据处理）
                std::this_thread::sleep_for(500ms);
            },
            pub_callback_group_ // 指定定时器回调组
        );
    }

    // 初始化订阅者
    void init_subscriber()
    {
        // 创建订阅者，绑定到 sub_callback_group_
        subscription_ = create_subscription<std_msgs::msg::String>(
            "topic",
            10,
            [this](const std_msgs::msg::String::SharedPtr msg)
            {
                // 订阅回调：处理接收到的消息
                {
                    std::lock_guard<std::mutex> lock(sub_mutex_);
                    RCLCPP_INFO(get_logger(), "Received: %s", msg->data.c_str());
                    sub_count_++;
                }
    
                // 模拟耗时操作（例如数据处理）
                std::this_thread::sleep_for(800ms);
            },
            options_sub  // 使用包含回调组的 SubscriptionOptions
        );
    }

    void cb_1()
    {
        while (1)
        {
            sleep(1);
            std::cout << "this is cb_1" << std::endl;
        }
    }

    void cb_2()
    {
        while (1)
        {
            sleep(1);
            std::cout << "this is cb_2" << std::endl;
        }
    }

    // 成员变量
    rclcpp::CallbackGroup::SharedPtr sub_callback_group_;
    rclcpp::CallbackGroup::SharedPtr pub_callback_group_;

    rclcpp::TimerBase::SharedPtr sub_test_;
    rclcpp::TimerBase::SharedPtr sub_test_2_;

    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr pub_timer_;
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscription_;

    rclcpp::SubscriptionOptions options_sub;

    // 共享数据（示例用计数器）
    std::mutex pub_mutex_;
    int pub_count_ = 0;
    std::mutex sub_mutex_;
    int sub_count_ = 0;
};

int main(int argc, char const *argv[])
{
    // 2.初始化ROS2客户端；
    rclcpp::init(argc, argv);
    auto node = std::make_shared<Mynode>();
    // 4.调用spain函数，并传入节点对象指针；
    // 创建多线程执行器（默认线程数 = CPU核心数）
    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(node);
    // RCLCPP_INFO(node->get_logger(), "Node started. Spinning...");
    executor.spin();
    // 5.资源释放
    rclcpp::shutdown();
    return 0;
}