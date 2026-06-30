#!/usr/bin/env python3
# coding=utf-8

import rospy
import time


def check_params(param_fun):
    while not rospy.is_shutdown():
        param = param_fun
        if param is not None:
            print("[INFO] param get")
            return param
        time.sleep(0.1)
