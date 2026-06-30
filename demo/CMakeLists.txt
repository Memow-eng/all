cmake_minimum_required(VERSION 3.0.2)
project(demo)

# 设置 C++17 标准
add_compile_options(-std=c++17)

# 添加依赖项
find_package(catkin REQUIRED COMPONENTS
  roscpp
  rospy
  std_msgs
  pcl_ros 
  base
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

# CMAKE_SOURCE_DIR::          catkin_ws/src


# 头文件搜索路径
include_directories(
  ${catkin_INCLUDE_DIRS}
  /home/jun/catkin_ws/src/all/demo/src
  /home/jun/catkin_ws/src/all/pos_control/src
  /home/jun/catkin_ws/src/all/base/src
  /home/jun/catkin_ws/src/all/cloud/src
)


# 添加自定义消息文件
#add_message_files(
 # FILES
# )

# 生成消息
# 生成消息
# generate_messages(
#   DEPENDENCIES
 #  std_msgs
# )

# 配置 catkin 包
catkin_package(
  CATKIN_DEPENDS roscpp mavros_msgs std_msgs geometry_msgs
)

# 通用的目标链接和依赖
macro(add_executable_with_dependencies target_name)
  add_executable(${target_name} ${ARGN})
  add_dependencies(${target_name} ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
  target_link_libraries(${target_name} ${catkin_LIBRARIES} rt)
endmacro()


add_executable_with_dependencies(demo_simple_path src/demo_simple_path.cpp)
add_executable_with_dependencies(demo_simple_path2 src/demo_simple_path2.cpp)


add_executable_with_dependencies(demo_mem src/demo_mem.cpp)

add_executable_with_dependencies(land src/demo_land.cpp)









