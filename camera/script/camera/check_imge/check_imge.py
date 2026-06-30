#!/usr/bin/env python3
# coding=utf-8
try:
    import rospy
except ImportError:
    pass
import time



def check_img_blank(get_img):
    try:
        while not rospy.is_shutdown():
            img = get_img
            if img is not None:
                print("[INFO] Get img")
                break
            print("[INFO] img is None")
            time.sleep(0.1)
    except NameError:
        while True:
            img = get_img
            if img is not None:
                print("[INFO] Get img")
                break
            print("[INFO] img is None")
            time.sleep(0.1)
