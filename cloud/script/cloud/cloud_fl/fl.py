import rospy
import open3d as o3d
from base_msgs.msg import cloud_data
import numpy as np


class cloud_fl:
    def __init__(self, **k):
        # self.MAX_POINTS = k.get('MAX_POINTS', 10000)
        # self.is_send = k.get('is_send', False)
        # send_name = k.get('send_name', 'cloud_data_voxel')

        # if self.is_send:
        #     self.pub = rospy.Publisher(send_name, cloud_data, queue_size=10000)
        #     self.point_send = cloud_data()

        # rospy.Subscriber("cloud_data", cloud_data, self.callback)

        self.buffer = [] 

        self.static_steps = []

    '''....注册..........................................................................'''
    def reg_static(self, func_or_steps):
        if callable(func_or_steps):
            self.static_steps.append(func_or_steps)
        elif isinstance(func_or_steps, list):
            self.static_steps.extend(func_or_steps)
        elif isinstance(func_or_steps, dict):
            for step_name, step_func in func_or_steps.items():
                self.static_steps.append(step_func)

    def reg_dynamic(self):
        pass
    '''..............................................................................'''

    def run_steps(self, cloud_data):
        for step in self.static_steps:
            cloud_data = step(cloud_data = cloud_data)
        return cloud_data


    def run(self, clouds):
            return self.run_steps(clouds)

        
    # def run(self, hz=60):
    #     if len(self.buffer) > 0:
    #         points_to_process = self.buffer.copy()
    #         self.buffer.clear()  

    #         cur_data = self.run_steps(points_to_process)

    #         points = np.asarray(cur_data)

    #         if self.is_send:
    #             for i, p in enumerate(points):
    #                 self.point_send.x = p[0]
    #                 self.point_send.y = p[1]
    #                 self.point_send.z = p[2]
    #                 self.point_send.id = i
                    
    #                 self.pub.publish(self.point_send)

        # self.update(hz)

    '''....其它..........................................................................'''

    # def update(self, hz):
        # rospy.sleep(1 / hz)

    # def callback(self, data):
        # if len(self.buffer) < self.MAX_POINTS:
        #     self.buffer.append([data.x, data.y, data.z])


