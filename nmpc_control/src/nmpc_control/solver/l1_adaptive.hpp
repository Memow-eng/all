#pragma once
/**
 * L1 自适应控制器
 * 
 * 基于 RAL 2021 L1-NMPC 论文
 * 运行频率: 与 base init 主循环同频 (200Hz+)
 * 
 * 功能: 估计匹配/非匹配不确定性，补偿模型失配
 *       包括: 风扰动、负载变化、气动系数误差
 */

#include <Eigen/Dense>
#include "base/sys/define/define.hpp"

namespace nmpc
{

class L1Adaptive
{
public:
    // 参数
    f64 omega_cutoff = 20.0;    // 低通滤波器截止频率 rad/s
    Eigen::Vector3d As = {-10, -10, -10};  // Hurwitz 自适应增益
    f64 mass = 0.75;

    // 内部状态
    Eigen::Vector3d sigma_hat = Eigen::Vector3d::Zero();  // 扰动估计
    Eigen::Vector3d x_hat = Eigen::Vector3d::Zero();       // 预测速度
    Eigen::Vector3d u_L1 = Eigen::Vector3d::Zero();        // 补偿输出
    Eigen::Vector3d u_L1_filtered = Eigen::Vector3d::Zero(); // 滤波后

    /**
     * 更新 L1 自适应控制器
     * 
     * @param v_measured  测量速度 (全局系)
     * @param v_predicted NMPC 预测的速度 (全局系)
     * @param R           当前旋转矩阵
     * @param dt          时间步长
     * @return            补偿力 (全局系, 需加到推力上)
     */
    Eigen::Vector3d update(
        const Eigen::Vector3d& v_measured,
        const Eigen::Vector3d& v_predicted,
        const Eigen::Matrix3d& R,
        f64 dt)
    {
        // 1. 预测误差
        Eigen::Vector3d e = x_hat - v_measured;

        // 2. 扰动估计 (分段常数自适应律)
        //    σ̂ = -Φ⁻¹(Δt) · exp(As·Δt) · e
        for (i32 i = 0; i < 3; i++)
        {
            f64 phi_inv = As(i) / (std::exp(As(i) * dt) - 1.0);
            sigma_hat(i) = -phi_inv * std::exp(As(i) * dt) * e(i);
        }

        // 3. 控制律 (低通滤波)
        //    u_L1 = -C(s) · σ̂  → 离散化: u_L1 += α·(target - u_L1)
        f64 alpha = 1.0 - std::exp(-omega_cutoff * dt);
        Eigen::Vector3d target = -sigma_hat;
        u_L1_filtered = u_L1_filtered + alpha * (target - u_L1_filtered);

        // 4. 更新预测器
        //    x̂̇ = f_nominal + As·(x̂-x) + σ̂
        for (i32 i = 0; i < 3; i++)
        {
            x_hat(i) += (As(i) * e(i) + sigma_hat(i)) * dt;
        }

        // 5. 投影到推力补偿 (转换为机体系的力增量)
        //    NMPC 输出 T·e3, L1 补偿 ΔF 在全局系
        //    需要把 ΔF 转到机体系后加到推力上
        Eigen::Vector3d delta_force = mass * u_L1_filtered;

        return delta_force;
    }

    /**
     * 将 L1 补偿转换为推力增量和角速度增量
     * 
     * @param delta_force  L1 输出的补偿力 (全局系)
     * @param R            当前旋转矩阵
     * @param current_T    当前 NMPC 推力
     * @return             {推力增量, 角速度增量}
     */
    std::pair<f64, Eigen::Vector3d> to_thrust_bodyrate(
        const Eigen::Vector3d& delta_force,
        const Eigen::Matrix3d& R,
        f64 current_T)
    {
        // 总期望力 = NMPC推力方向 + L1补偿
        Eigen::Vector3d e3(0, 0, 1);
        Eigen::Vector3d F_nmpc = current_T * R * e3;
        Eigen::Vector3d F_total = F_nmpc + delta_force;

        // 期望推力大小
        f64 T_new = F_total.norm();
        f64 dT = T_new - current_T;

        // 期望推力方向 → 角速度增量 (简化: 小角度近似)
        Eigen::Vector3d z_desired = F_total.normalized();
        Eigen::Vector3d z_current = R * e3;
        Eigen::Vector3d error_axis = z_current.cross(z_desired);

        // 简单P控制产生角速度增量
        f64 Kp_angle = 5.0;
        Eigen::Vector3d dw = R.transpose() * (Kp_angle * error_axis);

        return {dT, dw};
    }

    void reset()
    {
        sigma_hat.setZero();
        x_hat.setZero();
        u_L1.setZero();
        u_L1_filtered.setZero();
    }
};

} // namespace nmpc
