#!/usr/bin/env python3
# coding=utf-8

import rospy
import time
from camera import image_getter, use_rostopic, use_video, use_camera
from camera import show_image

from camera import check_img_blank


from app_path import check_params
from app_path import share_mems

rospy.init_node('test')

check_params(rospy.get_param('yawl_img_end', default=0))

img_w = rospy.get_param('yawl_img_size/w', default=320)
img_h = rospy.get_param('yawl_img_size/h', default=240)
fre = rospy.get_param('yawl_img_fre', default=30)



# # # # # # # # # # # # # # # # # # # # # # #  video  和  topic
flag = 'camera'





if flag == 'video':
    img_getter = image_getter(use_video("/home/cwkj/rectangle1.mp4"))
elif flag == 'topic':
    img_getter = image_getter(use_rostopic(topic = "/d435/color/image_raw"))
elif flag == 'camera':
    img_getter = image_getter(use_camera(num = 0))

show = show_image()


share = share_mems('image_down')
share.unlink()
share.create(size = img_w * img_h * 3)
check_img_blank(img_getter.get_image)


if flag == 'video':
    while not rospy.is_shutdown():
        img = img_getter.get_image()
        
        if img is None:
            img_getter.reset_video()  
            img = img_getter.get_image() 

        share.write_data(img.tobytes())  
        time.sleep(1 / fre)
        img = show.draw_grid(img)
        show.show_fps(img, 30)
elif flag == 'topic' or flag == 'camera':
    while not rospy.is_shutdown():
        img = img_getter.get_image()
        if img is None: continue
        # print(img)
        
        share.write_data(img.tobytes())
        time.sleep(1 / fre)

        # img = show.draw_grid(img)
        # show.show_fps(img, 30)













