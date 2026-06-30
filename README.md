# all

`all` is a ROS/Catkin UAV autonomy code collection. It contains early-stage
modules for shared base utilities, custom messages, camera transport and image
processing, point-cloud processing, path planning, position control, debugging,
demo missions, and NMPC experiments.

## Packages

```text
all/
├── base/             Shared runtime utilities and initialization node
├── base_msgs/        Custom ROS messages for position and cloud data
├── camera/           Image acquisition, transfer, display, and processing scripts
├── camera_encoder/   Image-processing/code-generation experiments
├── cloud/            Point-cloud acquisition, filtering, display, and helpers
├── debug/            Debug node and launch/config files
├── demo/             Mission demos such as waypoint/path and landing examples
├── nmpc_control/     Nonlinear MPC controller experiments for quadrotors
├── path_plan/        Lazy Theta* and vector-field based planning experiments
└── pos_control/      Position-control helper headers
```

## Environment

This repository is intended to be cloned under a catkin workspace:

```bash
cd ~/catkin_ws/src
git clone git@github.com:Memow-eng/all.git
cd ~/catkin_ws
catkin build base_msgs base pos_control camera cloud debug demo path_plan nmpc_control camera_encoder
source devel/setup.bash
```

Common dependencies:

- ROS Noetic
- `roscpp`, `rospy`, `std_msgs`, `geometry_msgs`
- `mavros_msgs`
- `pcl_ros`
- PCL / VTK for point-cloud visualization modules
- Python 3 for the helper scripts

## Typical Commands

```bash
# Base initialization
rosrun base init

# Camera demo scripts
rosrun camera get_send_image.py
rosrun camera remote_show.py

# Point-cloud demo scripts
rosrun cloud get_send_cloud.py
rosrun cloud remote_show.py

# Mission demos
roslaunch demo demo.launch

# NMPC experiment
roslaunch nmpc_control config.launch
```

## Notes

Generated folders, temporary experiments, archives, Python bytecode, ROS logs,
bags, and copied third-party cache directories are ignored by git. The repository
keeps the source code, configs, launch files, message definitions, and Gazebo
sensor model files needed to understand and reuse the project.
