#!/usr/bin/env python3
# coding=utf-8
# pylint: disable=import-error


import sys
import os


script_dir = os.path.dirname(os.path.abspath(__file__))


base_app_path = os.path.abspath(os.path.join(script_dir, '../../../optimization/script/method_opt'))


sys.path.append(base_app_path)

print(base_app_path)

import hsv_cl