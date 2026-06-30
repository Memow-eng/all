#!/usr/bin/env python3
# coding=utf-8

import rospy
from sensor_msgs.msg import LaserScan, PointCloud2
from cloud import cloud_get
from app_path import check_params
from cloud import cloud_fl, cloud_fl_mode
from functools import partial


'''..|.............配置 ....................................................................................'''
'''..v.................................................................................................'''


# topic_name = '/livox/lidar'  
# cloud_type = PointCloud2  

topic_name = '/cloud_registered'  
cloud_type = PointCloud2 


'''
laserscan_get : LaserScan类型

'''


'''..^.............配置 ....................................................................................'''
'''..|.................................................................................................'''


rospy.init_node('get_send_cloud')  


'''..|.............参数读取....................................................................................'''
'''..v.................................................................................................'''
check_params(rospy.get_param('yaml_cloud_end', default=0))
size = rospy.get_param('yaml_cloud_buffer_size', default=2000)
min_x = rospy.get_param('yaml_limit_x_min', default=-1)
min_y  = rospy.get_param('yaml_limit_y_min', default=-1)
min_z  = rospy.get_param('yaml_limit_z_min', default=-1)


max_x  = rospy.get_param('yaml_limit_x_max', default=1)
max_y  = rospy.get_param('yaml_limit_y_max', default=1)
max_z  = rospy.get_param('yaml_limit_z_max', default=1)


'''..^.............参数读取....................................................................................'''
'''..|.................................................................................................'''



get = cloud_get(buffer_size = 8 + 24 * size)




'''..|.............滤波参数....................................................................................'''
'''..v.................................................................................................'''
fil = cloud_fl_mode()
ffl= cloud_fl()



to_voxel = partial(fil.filter_voxel, voxel_size=0.1)    # 网格精度
to_range = partial(fil.filter_range, min_bound=[min_x, min_y, min_z], max_bound=[max_x, max_y, max_z])  # 空间范围
limit_z = partial(fil.limit_z, z_limit = (-0.1, 0.1))   # 读取  机体z轴范围的点云
# filter_plane = partial(fil.filter_plane, r = 2)  

ffl.reg_static({
    # 'filter_plane': filter_plane,
    'limit_z': limit_z,
    "filter_voxel": to_voxel,
    "filter_range": to_range,
})


'''..^.............滤波参数....................................................................................'''
'''..|.................................................................................................'''






rospy.Subscriber(topic_name, cloud_type, partial(get.pointcloud2_get, run_mode=ffl.run), queue_size=10000)

rospy.spin()
