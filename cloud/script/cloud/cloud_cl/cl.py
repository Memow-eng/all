import rospy
from base_msgs.msg import cloud_data
import open3d as o3d
from app_path import DelayTick
import numpy as np
import os
import time

class cloud_cl():
    def __init__(self, **k):
        '''.......参数...............'''

        '''.......参数...............'''
        self.process_steps = []
        self.step_results = {} 
        self.step_params = {} 

    def register_cl(self, func_or_steps):
        if callable(func_or_steps):
            self.process_steps.append(func_or_steps)
        elif isinstance(func_or_steps, list):
            self.process_steps.extend(func_or_steps)
        elif isinstance(func_or_steps, dict):
            for step_name, step_func in func_or_steps.items():
                self.process_steps.append(step_func)


    def set_step_params(self, **params):
        for step_name, new_params in params.items():
            if step_name in self.step_params:
                self.step_params[step_name].update(new_params) 
            else:
                self.step_params[step_name] = new_params

    def get_step_result(self, step_name, index=0):
        results = self.step_results.get(step_name, None)
        
        if results is None: return None
        
        if not isinstance(results, tuple):  return results
        
        if len(results) > 1:    return results[index]
        return results[0] 


    def run(self, buffer):
        if len(buffer) > 0 and len(self.process_steps) > 0:
            for step in self.process_steps:
                step_params = self.step_params.get(step.__name__, {})

                results = step(cloud_data=buffer, **step_params)

                self.step_results[step.__name__] = results


                buffer = results[0] if isinstance(results, tuple) else results
        return buffer

    def save_point_cloud(self, clouds, file_path="cloud_points.ply"):
        clouds = np.array(clouds, copy=True)
        pc = o3d.geometry.PointCloud()
        pc.points = o3d.utility.Vector3dVector(clouds)
        o3d.io.write_point_cloud(file_path, pc)
        print(f"点云已保存到 {file_path}")

    def load_point_cloud_as_buffer(self, file_path):
        pcd = o3d.io.read_point_cloud(file_path)

        points = np.asarray(pcd.points, dtype=np.float64)

        return points


