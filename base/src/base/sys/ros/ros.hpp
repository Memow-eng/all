#pragma once

#include "base/sys/define/define.hpp"
#include <chrono>
#include <unordered_map>
#include <unordered_set>

using namespace std;

class MYROS 
{
    private:
        int _argc;
        char** _argv;
        string _name;
        std::unordered_map<std::string, std::chrono::steady_clock::time_point> timeout_map;

        std::unordered_map<std::string, std::map<i32, std::function<u8()>>> named_tasks;
    public:
        MYROS(int argc, char** argv, const string& name);

        // 非阻塞延迟
        void Delay(u64 ms);

        // 创建定时器
        ros::Timer Create_Timer(const ros::Duration& duration, function<void(const ros::TimerEvent&)> callback);

        // 关闭 当前节点
        void Shutdown();

        // 回调调用频率
        void SpinOnce(u32 rate_hz);

        // 等待参数
        void Wait_Param(const std::string& name);

        // 打印
        void INFO(const string& msg);

        void init_timeout(const std::string& name, u32 seconds);

        // 超时返回 0
        bool timeout(const std::string& name);

        void register_task(const std::string& name, i32 id, std::function<u8()> task);

        // 执行所有注册的函数一次
        void run_task(const std::string& start_name);
};




MYROS::MYROS(int argc, char** argv, const string& name) :
    _argc(argc),
    _argv(argv),
    _name(name)
{
    ros::init(_argc, _argv, name);
    
}

void MYROS::init_timeout(const std::string& name, u32 seconds)
{
    timeout_map[name] = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
}

bool MYROS::timeout(const std::string& name)
{
    auto it = timeout_map.find(name);
    if (it == timeout_map.end()) return false;
    return std::chrono::steady_clock::now() < it->second;
}

void MYROS::Delay(u64 ms) 
{
    ros::WallDuration(ms / 1000.0).sleep();
}

ros::Timer MYROS::Create_Timer(const ros::Duration& duration, function<void(const ros::TimerEvent&)> callback) 
{
    return ros::NodeHandle().createTimer(duration, callback);
}

void MYROS::Shutdown()
{
    ros::shutdown();
}

void MYROS::SpinOnce(u32 rate_hz)
{
    ros::Rate loop_rate(rate_hz);
    while (ros::ok())
    {
        ros::spinOnce();
        loop_rate.sleep();
    }
}

void MYROS::Wait_Param(const std::string& name)
{
    INFO("waiting " + name + " ...");
    while (!ros::param::has(name))   ros::WallDuration(0.1).sleep();
    INFO("get " + name + " OK");
}

void MYROS::INFO(const string& msg)
{
    cout << "[INFO] " << msg << endl;
}

void MYROS::register_task(const std::string& name, i32 id, std::function<u8()> task)
{
    named_tasks[name][id] = task;
}

void MYROS::run_task(const std::string& name)
{
    auto it_name = named_tasks.find(name);
    if (it_name == named_tasks.end()) {return;}

    for (const auto& [id, task] : it_name->second) {task();}
}














