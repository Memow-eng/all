/**
 * NMPC 演示节点
 * 
 * 功能: 使用 NMPC 控制器执行路径飞行
 * 与 demo_simple_path 的区别:
 *   - demo_simple_path: 直接设置目标位置，PX4 的位置 PID 做跟踪
 *   - nmpc_demo: 设置目标位置到 aim_pos 共享内存，nmpc_node 读取后做最优轨迹规划
 * 
 * 使用方式:
 *   终端1: roslaunch px4 mavros_posix_sitl.launch ...
 *   终端2: roslaunch base config/config.launch && rosrun base init
 *   终端3: rosrun nmpc_control nmpc_node
 *   终端4: rosrun nmpc_control nmpc_demo
 */

#include "ros/ros.h"
#include "pos_control/pos/pos.hpp"
#include "base/sys/ros/ros.hpp"
#include "base/app/pos/pos_type.hpp"
#include "base/app/share_mem/share_mem.hpp"
#include <deque>


int main(int argc, char** argv)
{
    MYROS myros(argc, argv, "nmpc_demo");

    POS pos;

    // aim_pos: NMPC 控制器读取这个来确定飞行目标
    SHARE_MEM<POS_TYPE::XYZ> aim_pos("aim_pos");

    myros.INFO("===== NMPC Demo =====");

    // ======== 路径定义 ========
    // 在障碍物之间穿梭的路径
    std::deque<POS_TYPE::XYZ> path_nmpc =
    {
        {0.0, 0.0, 1.5},    // 起点悬停
        {2.0, 0.0, 1.5},    // 穿过第一排障碍物
        {2.0, 1.5, 1.5},    // 侧移
        {0.0, 1.5, 1.5},    // 穿回来
        {0.0, 0.0, 1.5},    // 回到起点
    };

    // ======== 方式一: 使用 POS (兼容原有框架) ========
    // 这种方式下 NMPC 通过 set_pos 共享内存间接控制
    // NMPC 的作用是在每个控制周期优化到达目标的最优轨迹
    pos.Create_Path("nmpc_path", path_nmpc);

    myros.INFO("Starting NMPC path...");
    myros.INFO("  NMPC node should be running in another terminal");
    myros.INFO("  rosrun nmpc_control nmpc_node");

    pos.Run_Path("nmpc_path");

// 先起飞到 1.5m
    pos.Take_Off(1.5, 0.7);
    myros.INFO("Take off done!");
    myros.INFO("NMPC path completed!");
// 降落
    myros.INFO("Landing...");
    pos.Land(0.5);
    myros.INFO("Landed!");
    // ======== 方式二: 直接写 aim_pos (NMPC 专用) ========
    // 如果想让 NMPC 做更自由的轨迹优化，直接设置目标
    // myros.INFO("Direct aim_pos mode...");
    // POS_TYPE::XYZ target;
    // target.x = 3.0;
    // target.y = 0.0;
    // target.z = 1.5;
    // aim_pos.Set(target);
    // ros::Duration(10.0).sleep();  // 让 NMPC 控制飞过去

    return 0;
}
