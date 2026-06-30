#!/usr/bin/env python3
"""
acados NMPC 求解器生成脚本

阶段二使用: 当 C++ 原型验证通过后，用这个脚本生成 acados 高性能求解器
生成的 C 代码可以直接替换 nmpc_solver.hpp 中的简化求解器

前置安装:
  pip3 install casadi acados-template

用法:
  python3 generate_acados_solver.py
  # 生成的文件在 ./acados_solver/ 目录
  # 将 .so 文件和 .json 复制到 nmpc_control 包中
"""

import casadi as ca
import numpy as np
import os

def create_quadrotor_model():
    """CasADi 符号化四旋翼动力学"""

    from acados_template import AcadosModel

    model = AcadosModel()
    model.name = 'quadrotor_nmpc'

    # 状态变量
    p = ca.SX.sym('p', 3)
    v = ca.SX.sym('v', 3)
    q = ca.SX.sym('q', 4)  # [w, x, y, z]
    w = ca.SX.sym('w', 3)
    x = ca.vertcat(p, v, q, w)

    # 控制输入
    T = ca.SX.sym('T')
    w_cmd = ca.SX.sym('w_cmd', 3)
    u = ca.vertcat(T, w_cmd)

    # 参数
    m = 0.75
    g = 9.81
    tau = 0.03
    D = ca.diag(ca.SX([0.3, 0.3, 0.15]))

    # 旋转矩阵
    qw, qx, qy, qz = q[0], q[1], q[2], q[3]
    R = ca.vertcat(
        ca.horzcat(1-2*(qy**2+qz**2), 2*(qx*qy-qw*qz), 2*(qx*qz+qw*qy)),
        ca.horzcat(2*(qx*qy+qw*qz), 1-2*(qx**2+qz**2), 2*(qy*qz-qw*qx)),
        ca.horzcat(2*(qx*qz-qw*qy), 2*(qy*qz+qw*qx), 1-2*(qx**2+qy**2))
    )

    e3 = ca.SX([0, 0, 1])

    # 动力学
    dp = v
    dv = (T * R @ e3 - R @ D @ R.T @ v) / m - g * e3

    # 四元数微分
    dqw = -0.5 * (qx*w[0] + qy*w[1] + qz*w[2])
    dqx =  0.5 * (qw*w[0] + qy*w[2] - qz*w[1])
    dqy =  0.5 * (qw*w[1] + qz*w[0] - qx*w[2])
    dqz =  0.5 * (qw*w[2] + qx*w[1] - qy*w[0])
    dq = ca.vertcat(dqw, dqx, dqy, dqz)

    dw = (w_cmd - w) / tau

    f_expl = ca.vertcat(dp, dv, dq, dw)

    model.x = x
    model.u = u
    model.xdot = ca.SX.sym('xdot', 13)
    model.f_expl_expr = f_expl
    model.f_impl_expr = model.xdot - f_expl

    return model


def generate_solver():
    """生成 acados OCP 求解器"""

    from acados_template import AcadosOcp, AcadosOcpSolver

    ocp = AcadosOcp()
    model = create_quadrotor_model()
    ocp.model = model

    nx = 13
    nu = 4
    N = 20
    Tf = 1.0

    ocp.dims.N = N
    ocp.solver_options.tf = Tf

    # 代价函数
    ocp.cost.cost_type = 'NONLINEAR_LS'
    ocp.cost.cost_type_e = 'NONLINEAR_LS'

    ocp.model.cost_y_expr = ca.vertcat(model.x, model.u)
    ocp.model.cost_y_expr_e = model.x

    # 权重
    W_diag = np.array([
        80, 80, 100,          # 位置
        20, 20, 30,           # 速度
        50, 30, 30, 10,       # 四元数
        5, 5, 5,              # 角速度
        0.1, 0.05, 0.05, 0.05 # 输入
    ])
    W = np.diag(W_diag)

    W_e_diag = np.array([
        240, 240, 300,
        60, 60, 90,
        150, 90, 90, 30,
        15, 15, 15,
    ])
    W_e = np.diag(W_e_diag)

    ocp.cost.W = W
    ocp.cost.W_e = W_e

    # 参考值
    y_ref = np.zeros(nx + nu)
    y_ref[6] = 1.0              # qw = 1
    y_ref[2] = 1.5              # z = 1.5m
    y_ref[nx] = 0.75 * 9.81    # hover thrust
    ocp.cost.yref = y_ref
    ocp.cost.yref_e = y_ref[:nx]

    # 约束
    ocp.constraints.lbu = np.array([0.2*0.75*9.81, -6, -6, -6])
    ocp.constraints.ubu = np.array([2.0*0.75*9.81,  6,  6,  6])
    ocp.constraints.idxbu = np.array([0, 1, 2, 3])

    x0 = np.zeros(nx)
    x0[6] = 1.0
    ocp.constraints.x0 = x0

    # 求解器选项
    ocp.solver_options.qp_solver = 'PARTIAL_CONDENSING_HPIPM'
    ocp.solver_options.hpipm_mode = 'BALANCE'
    ocp.solver_options.integrator_type = 'ERK'
    ocp.solver_options.sim_method_num_stages = 4
    ocp.solver_options.sim_method_num_steps = 1
    ocp.solver_options.nlp_solver_type = 'SQP_RTI'
    ocp.solver_options.nlp_solver_max_iter = 1
    ocp.solver_options.qp_solver_iter_max = 10
    ocp.solver_options.hessian_approx = 'GAUSS_NEWTON'

    # 生成
    solver = AcadosOcpSolver(ocp, json_file='quadrotor_nmpc.json')

    print("=" * 50)
    print("acados 求解器生成成功!")
    print(f"  状态维度: {nx}")
    print(f"  输入维度: {nu}")
    print(f"  预测步数: {N}")
    print(f"  预测时域: {Tf}s")
    print(f"  求解器: SQP_RTI + HPIPM")
    print("=" * 50)
    print()
    print("生成的文件:")
    print(f"  {os.getcwd()}/quadrotor_nmpc.json")
    print(f"  {os.getcwd()}/c_generated_code/")
    print()
    print("下一步: 将生成的代码集成到 nmpc_control 包中")

    return solver


if __name__ == '__main__':
    try:
        generate_solver()
    except ImportError as e:
        print(f"缺少依赖: {e}")
        print()
        print("请安装 acados:")
        print("  pip3 install casadi")
        print("  # acados 需要从源码编译:")
        print("  git clone https://github.com/acados/acados.git")
        print("  cd acados && mkdir build && cd build")
        print("  cmake .. -DACADOS_WITH_QPOASES=ON")
        print("  make -j$(nproc) && make install")
        print("  pip3 install -e ../interfaces/acados_template")
