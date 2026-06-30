#!/usr/bin/env python3
# coding=utf-8

import rospy
from cloud_path import cloud_show, cl_all, cloud_cl
from path_plan import path_plan_method ,Lazy_ThetaS_and_VFF_2d, avoid_set_pos
from app_path import check_params
import multiprocessing
import time
import os
from cloud_path import cloud_fl_mode


rospy.init_node('cloud_avoid') 


'''..|.............配置 ....................................................................................'''
'''..v.................................................................................................'''

check_params(rospy.get_param('yaml_cloud_end', default=0))
size = rospy.get_param('yaml_cloud_buffer_size', default=2000)

min_x = rospy.get_param('yaml_limit_x_min', default=0)
min_y  = rospy.get_param('yaml_limit_y_min', default=0)


max_x  = rospy.get_param('yaml_limit_x_max', default=0)
max_y  = rospy.get_param('yaml_limit_y_max', default=0)






'''...........共享内存时......................................................'''


show = cloud_show(get_mode = 'share_mem', 
                  share_buffer_size = size,
                  get_share_buffer_size = 200,
                  )
'''.................................................................'''




def clouds_cl(queue, **k):
    cl = cloud_cl()
    cal = cl_all
    fil = cloud_fl_mode()


    cl.register_cl([cal.cloud_collision, fil.filter_voxel])


    cl.set_step_params(
        cloud_collision = {"wheel": 0.3, 'is_out_all': 0, 'step': 0.1},
        filter_voxel = {"voxel_size": 0.2}
    )
    

    ad = path_plan_method(method = Lazy_ThetaS_and_VFF_2d(k_repel = 0.2, d_max = 3), # 斥力强度   ,斥力距离
                            layers_obs = 1,         # 障碍物扩展多少层
                            size = (min_x, max_x, min_y, max_y),  # 地图大小
                            grid_acc = 0.1,        # 网格精度
                            obs_only_add = 0,       # 0:障碍物实时刷新 1：只添加，不删除
                            update_obs_fre = 1,      # 障碍物刷新频率(每次几次循环删除)
                            show_mode = 4,           # 0:不显示路径， 1：显示路径 2：显示路径和障碍物 3:显示网格 4： 显示网格+路径
                            )


    while not rospy.is_shutdown():
        # start_time = time.perf_counter()

        clouds = show.get_clouds()

        clouds = cl.run(clouds)


        clouds = ad.run(clouds, fps = 1)

        # end_time = time.perf_counter()
        # print(f"laserscan_get 执行时间: {end_time - start_time:.6f} 秒")


        if not queue.full(): queue.put_nowait(clouds)

    







def clouds_show(queue, **k):
    fps = k.get('fps')

    show.check_black()

    while not rospy.is_shutdown():
        if not queue.empty():
            clouds = queue.get_nowait()
            show.show_fps(clouds, fps = fps)
            # show.show_plane()
        else: time.sleep(0.01)




if __name__ == "__main__":
    queue = multiprocessing.Queue(maxsize=1000)

    process1 = multiprocessing.Process(target=clouds_show, args=(queue, ), kwargs={'fps': 5})
    process2 = multiprocessing.Process(target=clouds_cl, args=(queue, ))

    process1.start()
    process2.start()


    pid = os.getpid()
    # print(f"当前进程号: {pid}")
    # print(f"1 PID: {process1.pid}")
    # print(f"2 PID: {process2.pid}")


    while not rospy.is_shutdown():
        time.sleep(0.5)

    avoid_set_pos().clear()
    os.system(f"kill -9 {pid} {process1.pid} {process2.pid}")


