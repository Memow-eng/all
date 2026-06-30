#!/usr/bin/env python3
# coding=utf-8
# pylint: disable=import-error


import sys
import os


script_dir = os.path.dirname(os.path.abspath(__file__))


base_app_path = os.path.abspath(os.path.join(script_dir, '../../../camera'))


sys.path.append(base_app_path)

print(base_app_path)

from script.camera import show_image
from script.camera import img_run_cl, img_cl, img_trans
from script.camera import image_getter, use_rostopic, use_video, check_img_blank
