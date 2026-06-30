#!/bin/bash
# ============================================================
#  把 D435 + Mid-360 传感器模型安装到 PX4 模型目录
#  然后用 PX4 原生方式启动（PX4 飞控 + 传感器 一起工作）
# ============================================================

set -e

PX4_DIR="$HOME/PX4-Autopilot"
GAZEBO_MODELS="$PX4_DIR/Tools/simulation/gazebo-classic/sitl_gazebo-classic/models"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo "======================================"
echo "  安装 iris_sensors 模型到 PX4"
echo "======================================"

# 检查 PX4
if [ ! -d "$GAZEBO_MODELS/iris" ]; then
    echo "错误: PX4 模型目录不存在: $GAZEBO_MODELS/iris"
    echo "请确认 PX4-Autopilot 安装路径"
    exit 1
fi

# 创建新模型目录
mkdir -p "$GAZEBO_MODELS/iris_sensors"

# 复制模型文件
cp "$SCRIPT_DIR/iris_sensors_model.sdf" "$GAZEBO_MODELS/iris_sensors/"
cp "$SCRIPT_DIR/iris_sensors_model.config" "$GAZEBO_MODELS/iris_sensors/model.config"

echo "✓ 模型已安装到: $GAZEBO_MODELS/iris_sensors/"
echo ""
echo "======================================"
echo "  启动命令"
echo "======================================"
echo ""
echo "# 每次启动前执行（或加到 ~/.bashrc）："
echo "cd ~/PX4-Autopilot"
echo 'source Tools/simulation/gazebo-classic/setup_gazebo.bash $(pwd) $(pwd)/build/px4_sitl_default'
echo 'export ROS_PACKAGE_PATH=$ROS_PACKAGE_PATH:$(pwd):$(pwd)/Tools/simulation/gazebo-classic/sitl_gazebo-classic'
echo ""
echo "# 启动 PX4 + iris（带传感器）+ 白色障碍物场景："
echo 'PX4_SIM_MODEL=iris_sensors roslaunch px4 mavros_posix_sitl.launch world:=$HOME/catkin_ws/src/uav_sim_platform/worlds/white_obstacle_world.world'
echo ""
echo "# 或者用默认空场景测试："
echo 'PX4_SIM_MODEL=iris_sensors roslaunch px4 mavros_posix_sitl.launch'
echo ""
echo "======================================"
echo "  传感器 Topic 列表"
echo "======================================"
echo ""
echo "  D435 深度相机:"
echo "    /d435/color/image_raw              RGB 640×480"
echo "    /d435/depth/image_rect_raw         深度图 848×480"
echo "    /d435/depth/color/points           PointCloud2"
echo "    /d435/infra1/image_rect_raw        左IR 848×480"
echo "    /d435/infra2/image_rect_raw        右IR 848×480"
echo ""
echo "  Mid-360 激光雷达:"
echo "    /mid360/points                     PointCloud2 (360°×59°)"
echo ""
echo "  IMU:"
echo "    /uav/imu/data                      200Hz"
echo ""
echo "  验证命令:"
echo '    rostopic list | grep -E "d435|mid360|imu"'
echo '    rostopic hz /d435/depth/color/points'
echo '    rostopic hz /mid360/points'
echo ""
