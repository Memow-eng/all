#!/usr/bin/env python3
# coding=utf-8


import rospy
from app_path import share_mems
from camera import show_image
from app_path import check_params

import struct
check_params(rospy.get_param('yawl_img_end', default=0))

img_w = rospy.get_param('yawl_img_size/w', default=320)
img_h = rospy.get_param('yawl_img_size/h', default=240)


share = share_mems("image_down")
share.create()

show = show_image()


while True:
    img = share.trans_to_img(img_w * img_h * 3, shape = (img_w, img_h, 3))
    # img = show.draw_grid(img)
    show.show_fps(img, 30)
    # show.save_data(img, "/home/cwkj/catkin_ws/src/all/camera/temp/camera.zip", 10)


while True:
    data1 = share.read_data(32)
    out_data = share.b_trans_int(data1)
    
    print(f"接收到的数据: {out_data}")







