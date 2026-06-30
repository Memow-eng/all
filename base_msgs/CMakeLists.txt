cmake_minimum_required(VERSION 3.0.2)
project(base_msgs)

# 设置 C++17 标准
add_compile_options(-std=c++17)

# 添加依赖项
find_package(catkin REQUIRED COMPONENTS
  roscpp
  rospy
  std_msgs
  message_generation  # 需要 message_generation 来生成消息
)
# 添加优化选项：Release 模式自动打开优化
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# 编译优化参数（根据不同编译器分别设置）
if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(
    -O3                # 最高级别优化
    -march=native      # 使用本机指令集，适合部署在单一机器
    -ffast-math        # 忽略浮点精度标准
    -funroll-loops     # 展开循环
)
endif()
# 头文件搜索路径
include_directories(
  ${catkin_INCLUDE_DIRS}
)

# 添加自定义消息文件
add_message_files(
  FILES
  position/fly_pos.msg
  position/cloud_data.msg
)

# 生成消息
generate_messages(
  DEPENDENCIES
  std_msgs  # 依赖 std_msgs
)

# 配置 catkin 包
catkin_package(
  CATKIN_DEPENDS message_runtime  # 需要 message_runtime 运行时依赖
)


