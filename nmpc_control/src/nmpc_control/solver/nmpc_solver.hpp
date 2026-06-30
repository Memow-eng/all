#pragma once
/**
 * NMPC 求解器 - 四旋翼非线性模型预测控制
 * 
 * 设计思路：
 *   阶段一(本文件): 纯 C++/Eigen 实现，无外部依赖，方便编译调试
 *   阶段二: 替换为 acados 生成的 C 代码求解器 (100Hz RTI)
 * 
 * 本实现采用简化的梯度下降 + 多步射击法，能跑 30-50Hz
 * 满足仿真测试需求。后续接入 acados 后可达 100Hz+
 */

#include <Eigen/Dense>
#include <Eigen/Geometry>
#include <vector>
#include <cmath>
#include <algorithm>
#include "base/sys/define/define.hpp"

namespace nmpc
{

// ============================================================
//  物理参数（需要根据实际飞机辨识）
// ============================================================
struct QuadParams
{
    f64 mass      = 0.75;     // kg
    f64 gravity   = 9.81;     // m/s^2
    f64 arm_len   = 0.13;     // 电机臂长 m
    f64 k_f       = 8.5e-6;   // 推力系数
    f64 k_m       = 1.2e-7;   // 力矩系数
    f64 tau_motor = 0.03;     // 角速度环时间常数 s

    // 惯性矩阵
    Eigen::Vector3d J = {0.0025, 0.0025, 0.005};

    // 气动阻力系数 (高速飞行时关键！)
    Eigen::Vector3d D = {0.3, 0.3, 0.15};

    // 执行器约束
    f64 T_min     = 0.2 * 0.75 * 9.81;   // 最小推力
    f64 T_max     = 2.0 * 0.75 * 9.81;   // 最大推力
    f64 omega_max = 6.0;                   // 最大角速度指令 rad/s
};

// ============================================================
//  状态与输入定义 (13维 + 4维)
// ============================================================
struct State
{
    Eigen::Vector3d    p;     // 位置
    Eigen::Vector3d    v;     // 速度
    Eigen::Quaterniond q;     // 姿态
    Eigen::Vector3d    omega; // 角速度

    static constexpr int DIM = 13;

    // 转为向量
    Eigen::Matrix<f64, 13, 1> to_vec() const
    {
        Eigen::Matrix<f64, 13, 1> x;
        x.segment<3>(0) = p;
        x.segment<3>(3) = v;
        x(6)  = q.w(); x(7)  = q.x(); x(8)  = q.y(); x(9) = q.z();
        x.segment<3>(10) = omega;
        return x;
    }

    // 从向量恢复
    static State from_vec(const Eigen::Matrix<f64, 13, 1>& x)
    {
        State s;
        s.p     = x.segment<3>(0);
        s.v     = x.segment<3>(3);
        s.q     = Eigen::Quaterniond(x(6), x(7), x(8), x(9)).normalized();
        s.omega = x.segment<3>(10);
        return s;
    }
};

struct Input
{
    f64 thrust;              // 总推力
    Eigen::Vector3d omega_cmd; // 目标角速度

    static constexpr int DIM = 4;

    Eigen::Vector4d to_vec() const
    {
        return Eigen::Vector4d(thrust, omega_cmd.x(), omega_cmd.y(), omega_cmd.z());
    }

    static Input from_vec(const Eigen::Vector4d& u)
    {
        return {u(0), Eigen::Vector3d(u(1), u(2), u(3))};
    }
};

// ============================================================
//  四旋翼动力学模型 (含非线性气动阻力)
// ============================================================
class QuadDynamics
{
public:
    QuadParams params;

    /**
     * 连续时间动力学: dx/dt = f(x, u)
     */
    Eigen::Matrix<f64, 13, 1> dynamics(const State& s, const Input& u) const
    {
        Eigen::Matrix<f64, 13, 1> dxdt;

        // 旋转矩阵
        Eigen::Matrix3d R = s.q.toRotationMatrix();
        Eigen::Vector3d e3(0, 0, 1);

        // --- 位置微分 ---
        dxdt.segment<3>(0) = s.v;

        // --- 速度微分 (含气动阻力) ---
        Eigen::Vector3d f_thrust = u.thrust * R * e3;
        Eigen::Matrix3d D_mat = Eigen::Vector3d(params.D).asDiagonal();
        Eigen::Vector3d f_drag = -R * D_mat * R.transpose() * s.v;
        dxdt.segment<3>(3) = (f_thrust + f_drag) / params.mass
                              - params.gravity * e3;

        // --- 四元数微分 ---
        Eigen::Quaterniond omega_quat(0, s.omega.x(), s.omega.y(), s.omega.z());
        Eigen::Quaterniond dq;
        dq.w() = -0.5 * s.omega.dot(Eigen::Vector3d(s.q.x(), s.q.y(), s.q.z()));
        dq.x() =  0.5 * (s.q.w() * s.omega.x() + s.omega.y() * s.q.z() - s.omega.z() * s.q.y());
        dq.y() =  0.5 * (s.q.w() * s.omega.y() + s.omega.z() * s.q.x() - s.omega.x() * s.q.z());
        dq.z() =  0.5 * (s.q.w() * s.omega.z() + s.omega.x() * s.q.y() - s.omega.y() * s.q.x());
        dxdt(6) = dq.w(); dxdt(7) = dq.x(); dxdt(8) = dq.y(); dxdt(9) = dq.z();

        // --- 角速度微分 (一阶惯性环) ---
        dxdt.segment<3>(10) = (u.omega_cmd - s.omega) / params.tau_motor;

        return dxdt;
    }

    /**
     * RK4 离散化: x_{k+1} = rk4(x_k, u_k, dt)
     */
    State rk4_step(const State& s, const Input& u, f64 dt) const
    {
        auto x = s.to_vec();

        auto f = [&](const Eigen::Matrix<f64,13,1>& xv, const Input& uv) {
            return dynamics(State::from_vec(xv), uv);
        };

        auto k1 = f(x, u);
        auto k2 = f(x + 0.5*dt*k1, u);
        auto k3 = f(x + 0.5*dt*k2, u);
        auto k4 = f(x + dt*k3, u);

        auto x_next = x + (dt/6.0) * (k1 + 2*k2 + 2*k3 + k4);

        // 归一化四元数
        State s_next = State::from_vec(x_next);
        s_next.q.normalize();
        return s_next;
    }
};

// ============================================================
//  MPC 代价函数权重
// ============================================================
struct MPCWeights
{
    // 状态权重 Q
    Eigen::Vector3d w_pos   = {80, 80, 100};   // 位置
    Eigen::Vector3d w_vel   = {20, 20, 30};     // 速度
    Eigen::Vector4d w_quat  = {50, 30, 30, 10}; // 四元数 [w,x,y,z]
    Eigen::Vector3d w_omega = {5, 5, 5};        // 角速度

    // 输入权重 R
    f64 w_thrust   = 0.1;
    Eigen::Vector3d w_omega_cmd = {0.05, 0.05, 0.05};

    // 输入增量权重 R_delta (抑制抖动)
    f64 w_dthrust   = 1.0;
    Eigen::Vector3d w_domega = {0.5, 0.5, 0.5};
};

// ============================================================
//  参考轨迹点
// ============================================================
struct Reference
{
    Eigen::Vector3d    p_ref;
    Eigen::Vector3d    v_ref    = Eigen::Vector3d::Zero();
    Eigen::Quaterniond q_ref    = Eigen::Quaterniond::Identity();
    f64                yaw_ref  = 0.0;
};

// ============================================================
//  NMPC 求解器 (阶段一: 简化梯度法)
// ============================================================
class NMPCSolver
{
public:
    QuadDynamics  model;
    MPCWeights    weights;
    i32           N     = 20;       // 预测步数
    f64           dt    = 0.05;     // 预测步长 (50Hz → 1s预测)
    i32           iters = 3;        // 每次求解的优化迭代次数
    f64           alpha = 0.01;     // 梯度步长

    // 上一次的最优输入序列 (warm start)
    std::vector<Input> u_prev;
    bool initialized = false;

    NMPCSolver()
    {
        u_prev.resize(N);
        Input u_hover;
        u_hover.thrust = model.params.mass * model.params.gravity;
        u_hover.omega_cmd = Eigen::Vector3d::Zero();
        for (auto& u : u_prev) u = u_hover;
    }

    /**
     * 求解 NMPC，返回第一步最优控制输入
     * 
     * @param x0     当前状态
     * @param refs   参考轨迹 (长度 >= N)
     * @return       最优控制输入 u*_0
     */
    Input solve(const State& x0, const std::vector<Reference>& refs)
    {
        // Warm start: 左移上次的解
        if (initialized)
        {
            for (i32 i = 0; i < N-1; i++) u_prev[i] = u_prev[i+1];
            // 最后一步用悬停
            u_prev[N-1].thrust = model.params.mass * model.params.gravity;
            u_prev[N-1].omega_cmd = Eigen::Vector3d::Zero();
        }
        initialized = true;

        // 迭代优化
        auto u_seq = u_prev;
        for (i32 iter = 0; iter < iters; iter++)
        {
            // 前向预测
            std::vector<State> x_pred(N+1);
            x_pred[0] = x0;
            for (i32 k = 0; k < N; k++)
            {
                x_pred[k+1] = model.rk4_step(x_pred[k], u_seq[k], dt);
            }

            // 数值梯度 + 更新
            for (i32 k = 0; k < N; k++)
            {
                auto grad = compute_input_gradient(x_pred, u_seq, refs, k);
                Eigen::Vector4d u_vec = u_seq[k].to_vec() - alpha * grad;

                // 约束投影
                u_vec(0) = std::clamp(u_vec(0), model.params.T_min, model.params.T_max);
                u_vec(1) = std::clamp(u_vec(1), -model.params.omega_max, model.params.omega_max);
                u_vec(2) = std::clamp(u_vec(2), -model.params.omega_max, model.params.omega_max);
                u_vec(3) = std::clamp(u_vec(3), -model.params.omega_max, model.params.omega_max);

                u_seq[k] = Input::from_vec(u_vec);
            }
        }

        u_prev = u_seq;
        return u_seq[0];
    }

private:
    /**
     * 计算第k步输入的数值梯度 (有限差分)
     */
    Eigen::Vector4d compute_input_gradient(
        const std::vector<State>& x_pred,
        const std::vector<Input>& u_seq,
        const std::vector<Reference>& refs,
        i32 k)
    {
        Eigen::Vector4d grad = Eigen::Vector4d::Zero();
        f64 eps = 1e-4;

        auto u_base = u_seq[k].to_vec();
        f64 J_base = compute_cost_from(x_pred[k], u_seq, refs, k);

        for (i32 i = 0; i < 4; i++)
        {
            auto u_pert = u_base;
            u_pert(i) += eps;
            auto u_seq_pert = u_seq;
            u_seq_pert[k] = Input::from_vec(u_pert);

            // 重新前向预测从 k 开始
            f64 J_pert = compute_cost_from(x_pred[k], u_seq_pert, refs, k);
            grad(i) = (J_pert - J_base) / eps;
        }

        return grad;
    }

    /**
     * 从第 k 步开始计算代价
     */
    f64 compute_cost_from(
        const State& xk,
        const std::vector<Input>& u_seq,
        const std::vector<Reference>& refs,
        i32 k_start)
    {
        f64 cost = 0.0;
        State x = xk;

        for (i32 k = k_start; k < N; k++)
        {
            // 前向预测
            if (k > k_start) x = model.rk4_step(x, u_seq[k-1], dt);

            // 参考索引
            i32 ref_idx = std::min(k, (i32)refs.size()-1);
            const auto& ref = refs[ref_idx];

            // 状态代价
            Eigen::Vector3d ep = x.p - ref.p_ref;
            Eigen::Vector3d ev = x.v - ref.v_ref;
            Eigen::Quaterniond eq = ref.q_ref.inverse() * x.q;
            if (eq.w() < 0) eq.coeffs() *= -1; // 确保最短路径

            cost += ep.cwiseProduct(weights.w_pos).squaredNorm();
            cost += ev.cwiseProduct(weights.w_vel).squaredNorm();
            cost += weights.w_quat(0) * (1.0 - eq.w()) * (1.0 - eq.w());
            cost += weights.w_quat(1) * eq.x() * eq.x();
            cost += weights.w_quat(2) * eq.y() * eq.y();
            cost += weights.w_quat(3) * eq.z() * eq.z();

            // 输入代价
            f64 T_ref = model.params.mass * model.params.gravity;
            cost += weights.w_thrust * (u_seq[k].thrust - T_ref) * (u_seq[k].thrust - T_ref);
            cost += u_seq[k].omega_cmd.cwiseProduct(weights.w_omega_cmd).squaredNorm();

            // 输入增量代价 (抑制抖动)
            if (k > 0)
            {
                f64 dT = u_seq[k].thrust - u_seq[k-1].thrust;
                Eigen::Vector3d dw = u_seq[k].omega_cmd - u_seq[k-1].omega_cmd;
                cost += weights.w_dthrust * dT * dT;
                cost += dw.cwiseProduct(weights.w_domega).squaredNorm();
            }
        }

        return cost;
    }
};

} // namespace nmpc
