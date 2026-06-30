#!/usr/bin/env python3
# coding=utf-8
# pylint: disable=import-error
import sys
import os


script_dir = os.path.dirname(os.path.abspath(__file__))


base_app_path = os.path.abspath(os.path.join(script_dir, '../../../base/script'))


sys.path.append(base_app_path)

from app import share_mems 
from app import check_params
from app import DelayTick, run_once

