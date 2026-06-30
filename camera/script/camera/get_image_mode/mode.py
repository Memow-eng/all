#!/usr/bin/env python3
# coding=utf-8

try:
    import rospy
except ImportError:
    pass


from sensor_msgs.msg import Image
import numpy as np
from abc import ABC, abstractmethod
import cv2

class get_image_base(ABC): 
    @abstractmethod
    def get_image(self, **kwargs):
        pass



class use_rostopic(get_image_base):
    def __init__(self, topic="/d435/color/image_raw"):
        self.cv_image = None
        rospy.Subscriber(topic, Image, self._callback)

    def get_image(self, **kwargs):
        return self.cv_image

    def _callback(self, msg):
        try:
            np_arr = np.frombuffer(msg.data, np.uint8)
            
            width = msg.width
            height = msg.height
            # pixel_size = width * height
            # rospy.loginfo(f"width: {width}, height: {height}, pixel_size: {pixel_size}")
            self.cv_image = np_arr.reshape((height, width, 3))

        except Exception as e:
            rospy.logerr("图像数据转换错误: {}".format(e))



class use_camera(get_image_base):
    def __init__(self, num, width=640, height=480):
        self.cap = cv2.VideoCapture(num) 
        if not self.cap.isOpened():
            print("无法打开摄像头")
            exit()

        self.cap.set(cv2.CAP_PROP_FRAME_WIDTH, width)
        self.cap.set(cv2.CAP_PROP_FRAME_HEIGHT, height)

    def get_image(self, **kwargs):
        _, frame = self.cap.read()
        return frame
    




class use_video(get_image_base):
    def __init__(self, video_path, width=320, height=240):
        self.video_path = video_path
        self.cap = cv2.VideoCapture(self.video_path)
        self.cap.set(cv2.CAP_PROP_FRAME_WIDTH, width)
        self.cap.set(cv2.CAP_PROP_FRAME_HEIGHT, height)
    def get_image(self, **kwargs):
        size = kwargs.get('size', None)
        _, frame = self.cap.read()
        if size is not None:
            frame = cv2.resize(frame, size)
        return frame
    
    def reset_video(self):
        self.cap.set(cv2.CAP_PROP_POS_FRAMES, 0)



class use_img(get_image_base):
    def __init__(self, image_path):
        self.image_path = image_path
        self.frame = cv2.imread(self.image_path)
        
    def get_image(self, **k):
        size = k.get('size', None)
        if size is not None:
            self.frame = cv2.resize(self.frame, size)
        return self.frame