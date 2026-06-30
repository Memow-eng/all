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
                  get_share_buffer_size = 600,
                  )

'''.................................................................'''




show.check_black()

while not rospy.is_shutdown():
    clouds = show.get_clouds()

    show.show_fps(clouds, fps = 5)





