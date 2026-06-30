/**
 * NMPC 控制器 ROS 节点
 * 
 * 与 all 代码框架的集成方式：
 *   - 通过共享内存 "now_pos" 读取当前位姿（由 base/init 写入）
 *   - 通过共享内存 "set_pos" 写入目标位姿（替代 base/init 的简单位置发送）
 *   - 或者直接通过 MAVROS 发送 AttitudeTarget（绕过 base 的位置环）
 * 
 * 两种运行模式：
 *   模式1 (POSITION): NMPC 输出目标位置 → 写入 set_pos 共享内存 → base/init 处理
 *                      适合: 初期调试，NMPC 只做轨迹优化，底层位置环仍由 PX4 处理
 * 
 *   模式2 (ATTITUDE): NMPC 直接输出推力+角速度 → 通过 MAVROS 发送 → PX4 角速度环
 *                      适合: 高速敏捷飞行，NMPC 完全接管外环
 * 
 * 启动:
 *   rosrun nmpc_control nmpc_node
 */

#include "ros/ros.h"
#include <ros/package.h>

#include "base/sys/ros/ros.hpp"
#include "base/sys/define/define.hpp"
#include "base/ptc/list/list.hpp"
#include "base/ptc/topic/topic.hpp"
#include "base/app/pos/pos_type.hpp"
#include "base/app/share_mem/share_mem.hpp"
#include "base/app/tick/tick.hpp"

#include "nmpc_control/solver/nmpc_solver.hpp"
#include "nmpc_control/solver/l1_adaptive.hpp"

#include <geometry_msgs/PoseStamped.h>
#include <geometry_msgs/TwistStamped.h>
#include <mavros_msgs/AttitudeTarget.h>
#include <mavros_msgs/State.h>
#include <nav_msgs/Path.h>

#include <deque>
#include <mutex>

// ============================================================
//  运行模式
// ============================================================
enum class NMPCMode : u8
{
    POSITION = 0,  // 输出位置 → set_pos 共享内存
    ATTITUDE = 1   // 输出推力+角速度 → MAVROS AttitudeTarget
};

// ============================================================
//  全局变量
// ============================================================
static nmpc::State g_current_state;
static std::mutex g_state_mutex;
static bool g_state_valid = false;

// 参考轨迹 (由 path_plan 或外部节点设置)
static std::deque<nmpc::Reference> g_ref_trajectory;
static std::mutex g_ref_mutex;


// ============================================================
//  回调函数
// ============================================================
void odom_callback(const geometry_msgs::PoseStamped::ConstPtr& msg)
{
    std::lock_guard<std::mutex> lock(g_state_mutex);

    g_current_state.p = Eigen::Vector3d(
        msg->pose.position.x,
        msg->pose.position.y,
        msg->pose.position.z);

    g_current_state.q = Eigen::Quaterniond(
        msg->pose.orientation.w,
        msg->pose.orientation.x,
        msg->pose.orientation.y,
        msg->pose.orientation.z);

    g_state_valid = true;
}

void velocity_callback(const geometry_msgs::TwistStamped::ConstPtr& msg)
{
    std::lock_guard<std::mutex> lock(g_state_mutex);

    g_current_state.v = Eigen::Vector3d(
        msg->twist.linear.x,
        msg->twist.linear.y,
        msg->twist.linear.z);

    g_current_state.omega = Eigen::Vector3d(
        msg->twist.angular.x,
        msg->twist.angular.y,
        msg->twist.angular.z);
}


// ============================================================
//  主函数
// ============================================================
int main(int argc, char** argv)
{
    MYROS myros(argc, argv, "nmpc_control");
    MYLIST list;

    // ---- 等待参数加载 ----
    myros.Wait_Param("yaml_end");

    // ---- 读取参数 ----
    NMPCMode mode = static_cast<NMPCMode>(list.Get<i32>("yaml_nmpc_mode", 0));
    f64 control_freq = list.Get<f64>("yaml_nmpc_freq", 50.0);
    f64 predict_horizon = list.Get<f64>("yaml_nmpc_horizon", 1.0);
    i32 predict_steps = list.Get<i32>("yaml_nmpc_steps", 20);
    i32 opt_iters = list.Get<i32>("yaml_nmpc_iters", 3);
    u8 use_l1 = list.Get<i32>("yaml_nmpc_use_l1", 0);
    f64 target_z = list.Get<f64>("yaml_start_z", 1.5);

    myros.INFO("NMPC Controller Starting...");
    myros.INFO("  Mode: " + std::string(mode == NMPCMode::POSITION ? "POSITION" : "ATTITUDE"));
    myros.INFO("  Freq: " + std::to_string(control_freq) + " Hz");
    myros.INFO("  Horizon: " + std::to_string(predict_horizon) + " s");
    myros.INFO("  L1 Adaptive: " + std::string(use_l1 ? "ON" : "OFF"));

    // ---- 共享内存 (与 all 框架一致) ----
    SHARE_MEM<POS_TYPE::XYZ> now_pos("now_pos");
    SHARE_MEM<POS_TYPE::XYZ> set_pos("set_pos");
    SHARE_MEM<POS_TYPE::XYZ> aim_pos("aim_pos");

    // ---- ROS 订阅/发布 ----
    ros::NodeHandle nh;
    ros::Subscriber pose_sub = nh.subscribe(
        "/mavros/local_position/pose", 1, odom_callback);
    ros::Subscriber vel_sub = nh.subscribe(
        "/mavros/local_position/velocity_body", 1, velocity_callback);

    // ATTITUDE 模式的发布器
    ros::Publisher att_pub = nh.advertise<mavros_msgs::AttitudeTarget>(
        "/mavros/setpoint_raw/attitude", 1);

    // 预测轨迹可视化
    ros::Publisher path_pub = nh.advertise<nav_msgs::Path>(
        "/nmpc/predicted_path", 1);

    // ---- 初始化 NMPC 求解器 ----
    nmpc::NMPCSolver solver;
    solver.N = predict_steps;
    solver.dt = predict_horizon / predict_steps;
    solver.iters = opt_iters;

    // ---- 初始化 L1 自适应 ----
    nmpc::L1Adaptive l1;
    l1.mass = solver.model.params.mass;

    // ---- 控制循环 ----
    Tick tick(1000.0 / control_freq);  // ms

    myros.INFO("NMPC Control loop started at " + std::to_string(control_freq) + " Hz");

    while (ros::ok())
    {
        tick.Wait();
        ros::spinOnce();

        if (!g_state_valid) continue;

        // ==== 1. 读取当前状态 ====
        nmpc::State x0;
        {
            std::lock_guard<std::mutex> lock(g_state_mutex);
            x0 = g_current_state;
        }

        // 也从共享内存更新位置（确保和 base 一致）
        POS_TYPE::XYZ pos_now = *now_pos.Get();
        x0.p = Eigen::Vector3d(pos_now.x, pos_now.y, pos_now.z);

        // ==== 2. 构建参考轨迹 ====
        std::vector<nmpc::Reference> refs(solver.N);

        // 从共享内存读取目标位置
        POS_TYPE::XYZ aim = *aim_pos.Get();
        nmpc::Reference base_ref;
        base_ref.p_ref = Eigen::Vector3d(aim.x, aim.y, aim.z);
        if (base_ref.p_ref.norm() < 0.001)
        {
            // aim_pos 未设置，用悬停
            base_ref.p_ref = Eigen::Vector3d(pos_now.x, pos_now.y, target_z);
        }

        for (auto& r : refs) r = base_ref;

        // ==== 3. 求解 NMPC ====
        nmpc::Input u_opt = solver.solve(x0, refs);

        // ==== 4. L1 自适应补偿 (可选) ====
        if (use_l1)
        {
            Eigen::Matrix3d R = x0.q.toRotationMatrix();
            Eigen::Vector3d v_pred = refs[0].v_ref; // 简化: 用参考速度
            Eigen::Vector3d delta_f = l1.update(x0.v, v_pred, R, 1.0/control_freq);

            auto [dT, dw] = l1.to_thrust_bodyrate(delta_f, R, u_opt.thrust);
            u_opt.thrust += dT;
            u_opt.omega_cmd += dw;

            // 约束裁剪
            u_opt.thrust = std::clamp(u_opt.thrust,
                solver.model.params.T_min, solver.model.params.T_max);
            for (i32 i = 0; i < 3; i++)
                u_opt.omega_cmd(i) = std::clamp(u_opt.omega_cmd(i),
                    -solver.model.params.omega_max, solver.model.params.omega_max);
        }

        // ==== 5. 发送控制指令 ====
        if (mode == NMPCMode::POSITION)
        {
            // 模式1: NMPC 输出位置 → 共享内存 → base 处理
            // 用 NMPC 预测的第3步位置作为短期目标
            nmpc::State x_pred = x0;
            for (i32 k = 0; k < std::min(3, solver.N); k++)
                x_pred = solver.model.rk4_step(x_pred, solver.u_prev[k], solver.dt);

            POS_TYPE::XYZ target_pos;
            target_pos.x = x_pred.p.x();
            target_pos.y = x_pred.p.y();
            target_pos.z = x_pred.p.z();
            set_pos.Set(target_pos);
        }
        else // NMPCMode::ATTITUDE
        {
            // 模式2: NMPC 直接发送推力+角速度 → MAVROS
            mavros_msgs::AttitudeTarget cmd;
            cmd.header.stamp = ros::Time::now();
            cmd.type_mask = mavros_msgs::AttitudeTarget::IGNORE_ATTITUDE;
            // 归一化推力到 [0, 1]
            cmd.thrust = u_opt.thrust / solver.model.params.T_max;
            cmd.body_rate.x = u_opt.omega_cmd.x();
            cmd.body_rate.y = u_opt.omega_cmd.y();
            cmd.body_rate.z = u_opt.omega_cmd.z();
            att_pub.publish(cmd);
        }

        // ==== 6. 发布预测轨迹 (RViz 可视化) ====
        nav_msgs::Path path_msg;
        path_msg.header.stamp = ros::Time::now();
        path_msg.header.frame_id = "map";
        nmpc::State x_vis = x0;
        for (i32 k = 0; k < solver.N; k++)
        {
            x_vis = solver.model.rk4_step(x_vis, solver.u_prev[k], solver.dt);
            geometry_msgs::PoseStamped ps;
            ps.header = path_msg.header;
            ps.pose.position.x = x_vis.p.x();
            ps.pose.position.y = x_vis.p.y();
            ps.pose.position.z = x_vis.p.z();
            path_msg.poses.push_back(ps);
        }
        path_pub.publish(path_msg);
    }

    return 0;
}
