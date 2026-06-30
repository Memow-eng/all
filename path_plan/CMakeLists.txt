cmake_minimum_required(VERSION 3.0.2)
project(path_plan)

# 设置 C++17 标准
add_compile_options(-std=c++17)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加 ROS 依赖项
find_package(catkin REQUIRED COMPONENTS
  roscpp
  rospy
  std_msgs
  pcl_ros 
  base
)

# 添加 PCL 和 VTK 依赖
find_package(PCL REQUIRED COMPONENTS visualization)
find_package(VTK REQUIRED)

# 添加 OpenMP（可选）
find_package(OpenMP REQUIRED)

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

# 头文件路径
include_directories(
  ${catkin_INCLUDE_DIRS}
  ${PCL_INCLUDE_DIRS}
  ${VTK_INCLUDE_DIRS}
  /home/jun/catkin_ws/src/all/base/src
  /home/jun/catkin_ws/src/all/path_plan/src
  /home/jun/catkin_ws/src/all/cloud/src
  /home/jun/catkin_ws/src/all/pos_control/src
)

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

# 通用构建宏
macro(add_executable_with_dependencies target_name)
  add_executable(${target_name} ${ARGN})
  add_dependencies(${target_name} ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})

  # 是否启用 OpenMP
  if(OpenMP_CXX_FOUND)
    target_link_libraries(${target_name} OpenMP::OpenMP_CXX)
  endif()

  target_link_libraries(${target_name}
    ${catkin_LIBRARIES}
    ${PCL_LIBRARIES}
    ${VTK_LIBRARIES}
    rt
  )
endmacro()

# 添加目标
# add_executable_with_dependencies(Lazy_ThetaS_and_VFF_2d_c src/Lazy_ThetaS_and_VFF_2d_c.cpp)
