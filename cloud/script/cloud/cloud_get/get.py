import numpy as np
from app_path import check_params, DelayTick
import rospy
from app_path import share_mems
from sensor_msgs.msg import LaserScan
from cachetools import cached, TTLCache

from sensor_msgs import point_cloud2 as pc2

import time



class cloud_get(DelayTick):
    __slots__= ("buffer_size")
    def __init__(self, buffer_size = 8 + 24 * 1000):
        self.tick = DelayTick()

        check_params(rospy.get_param('yaml_cloud_end', default=0))
        self.fre = rospy.get_param('yaml_cloud_fre', default=30)
        # self.fre = 0.1

        self.share_nowpos = share_mems('now_pos')
        self.share_nowpos.create(size = 24)

        self.share_clouds = share_mems('clouds', buffer_size = buffer_size)
        self.share_clouds.unlink()
        self.share_clouds.create_buffer()

        self.offset_x = 0.0
        self.offset_y = 0.0  
        self.offset_z = 0.1 # 雷达高出
        self.theta = 0.0  

    @cached(TTLCache(maxsize=1024, ttl=60))
    def compute_angles(self, angle_min, angle_increment, length):
        return angle_min + np.arange(length) * angle_increment
    


    def calculate_cloud_data(self, ranges, angles, now_pos, offset_x, offset_y, offset_z, theta):
        x_vals = ranges * np.cos(angles + theta) + (now_pos[0] + offset_x)
        y_vals = ranges * np.sin(angles + theta) + (now_pos[1] + offset_y)
        z_vals = np.full_like(x_vals, now_pos[2] + offset_z)
        return x_vals, y_vals, z_vals


    def laserscan_get(self, msg, run_mode):
        if self.tick.delay_tick(1 / self.fre) == 0: return
        self.tick.reset()
        # start_time = time.perf_counter()

        now_pos = self.share_nowpos.unpack_double_new(self.share_nowpos.read_data(24), 3)

        angles = self.compute_angles(msg.angle_min, msg.angle_increment, len(msg.ranges))
        ranges = np.array(msg.ranges)

        mask = np.isfinite(ranges)
        ranges, angles = ranges[mask], angles[mask]

        x_vals, y_vals, z_vals = self.calculate_cloud_data(ranges, angles, now_pos, self.offset_x, self.offset_y, self.offset_z, self.theta)

        clouds_data = np.empty((len(x_vals), 3), dtype=np.float64)
        clouds_data[:, 0] = x_vals
        clouds_data[:, 1] = y_vals
        clouds_data[:, 2] = z_vals

        clouds_data = run_mode(clouds_data)

        # 测试
        # clouds_data = np.array([3.0, 3.0, 3.0], dtype=np.float64)

        clouds_data_b = clouds_data.tobytes()


        self.share_clouds.write_data_buffer(clouds_data_b)
        # end_time = time.perf_counter()
        # print(f"laserscan_get 执行时间: {end_time - start_time:.6f} 秒")


    def pointcloud2_get(self, msg, run_mode):
        if self.tick.delay_tick(1 / self.fre) == 0: return
        self.tick.reset()

        points = np.array(list(pc2.read_points(msg, field_names=("x", "y", "z"), skip_nans=True)))
        
        x_vals = points[:, 0]
        y_vals = points[:, 1]
        z_vals = points[:, 2]

        clouds_data = np.empty((len(x_vals), 3), dtype=np.float64)
        clouds_data[:, 0] = x_vals
        clouds_data[:, 1] = y_vals
        clouds_data[:, 2] = z_vals

        clouds_data = run_mode(clouds_data)
        clouds_data_b = clouds_data.tobytes()
        self.share_clouds.write_data_buffer(clouds_data_b)










