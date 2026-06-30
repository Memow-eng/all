#!/usr/bin/env python3
# coding=utf-8

import rospy
from cloud import cloud_show, cl_all, cloud_cl
from app_path import share_mems
import struct
from app_path import check_params
import numpy as np


rospy.init_node('cloud_show_test1') 
check_params(rospy.get_param('yaml_cloud_end', default=0))
size = rospy.get_param('yaml_cloud_buffer_size', default=2000)

'''...........共享内存时......................................................'''


show = cloud_show(get_mode = 'share_mem', 
                  share_buffer_size = size,
                  get_share_buffer_size = 2000,
                  )

'''.................................................................'''

cl = cloud_cl()

show.check_black()

while not rospy.is_shutdown():
    clouds = show.get_clouds()

    # 本地显示使用
    # show.show_fps(clouds, fps = 5)

    # cl.save_point_cloud(clouds,file_path="cloud_points.ply")
    # points = cl.load_point_cloud_as_buffer("cloud_points.ply")
    # print(points)


    # 远程显示使用
    show.save_clouds(clouds, filepath = "/home/cwkj/catkin_ws/src/all/cloud/temp/clouds.zip", fps = 5)




