cmake_minimum_required(VERSION 3.0.2)
project(nmpc_control)

add_compile_options(-std=c++17)

find_package(catkin REQUIRED COMPONENTS
  roscpp
  rospy
  std_msgs
  geometry_msgs
  mavros_msgs
  nav_msgs
  sensor_msgs
  pcl_ros
  base
  base_msgs
)

find_package(Eigen3 REQUIRED)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(
    -O3
    -march=native
    -ffast-math
    -funroll-loops
  )
endif()

# 头文件搜索路径 (与 all 代码风格一致)
include_directories(
  ${catkin_INCLUDE_DIRS}
  ${EIGEN3_INCLUDE_DIR}
  /home/jun/catkin_ws/src/all/nmpc_control/src
  /home/jun/catkin_ws/src/all/pos_control/src
  /home/jun/catkin_ws/src/all/base/src
  /home/jun/catkin_ws/src/all/cloud/src
)

catkin_package(
  CATKIN_DEPENDS roscpp mavros_msgs std_msgs geometry_msgs nav_msgs
)

# 通用宏 (与 all 代码风格一致)
macro(add_executable_with_dependencies target_name)
  add_executable(${target_name} ${ARGN})
  add_dependencies(${target_name} ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
  target_link_libraries(${target_name} ${catkin_LIBRARIES} rt)
endmacro()

# NMPC 控制器节点
add_executable_with_dependencies(nmpc_node src/nmpc_node.cpp)

# NMPC 演示节点
add_executable_with_dependencies(nmpc_demo src/nmpc_demo.cpp)
