#!/usr/bin/env python3
# coding=utf-8


import numpy as np
import cv2
import time
import zipfile
import tempfile
import os
import io
import base64
import zlib


class show_image:
    def __init__(self):
        self.frame_count = 0
        self.start_time = cv2.getTickCount()
        self.fps = 0
        self.num = 1000
    
    def show_image(self, img):
        if img is None: return
        cv2.imshow('image', img)
        cv2.waitKey(1)

    def show_fps(self, img, hz):
        if img is None: return
        cv2.waitKey(1)
        time.sleep(self.num / hz / 1000)
        
        self.frame_count += 1
        gettime = cv2.getTickCount()
        tick = cv2.getTickFrequency()
        if gettime - self.start_time >= tick:
            self.fps = self.frame_count / ((gettime - self.start_time) / tick)
            self.frame_count = 0
            self.start_time = gettime
        
        c_w = img.shape[1]
        
        if self.fps < hz and self.num / hz > 10:
            self.num = self.num - 1
        
        cv2.putText(img, f"FPS: {self.fps:.2f}", (c_w - 100, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 0), 1, cv2.LINE_AA)
        
        cv2.imshow('image', img)

        return self.fps
    
    def save_data(self, img, file_path, fps=1):
        if img is None:return

        try:
            npy_buffer = io.BytesIO()
            np.save(npy_buffer, img)
            npy_bytes = npy_buffer.getvalue()

            b64_encoded = base64.b64encode(npy_bytes)

            compressed_data = zlib.compress(b64_encoded, level=9)

            if not file_path.endswith('.zip'):
                file_path += '.zip'
            os.makedirs(os.path.dirname(file_path), exist_ok=True)

            with zipfile.ZipFile(file_path, mode='w', compression=zipfile.ZIP_STORED) as zf:
                zf.writestr('image.b64.zlib', compressed_data)

        except Exception as e:
            print(f"[ERROR] 保存图像失败: {e}")

    
    
    def stitch(self, scale, imgArray):
        rows = len(imgArray)
        cols = len(imgArray[0])
        rowsAvailable = isinstance(imgArray[0], list)
        width = imgArray[0][0].shape[1]
        height = imgArray[0][0].shape[0]
        if rowsAvailable:
            for x in range(0, rows):
                for y in range(0, cols):
                    imgArray[x][y] = cv2.resize(imgArray[x][y], (0, 0), None, scale, scale)
                    if len(imgArray[x][y].shape) == 2:
                        imgArray[x][y] = cv2.cvtColor(imgArray[x][y], cv2.COLOR_GRAY2BGR)
            imageBlank = np.zeros((height, width, 3), np.uint8)
            hor = [imageBlank] * rows
            for x in range(0, rows):
                hor[x] = np.hstack(imgArray[x])
            ver = np.vstack(hor)
        else:
            for x in range(0, rows):
                imgArray[x] = cv2.resize(imgArray[x], (0, 0), None, scale, scale)
                if len(imgArray[x].shape) == 2:
                    imgArray[x] = cv2.cvtColor(imgArray[x], cv2.COLOR_GRAY2BGR)
            hor = np.hstack(imgArray)
            ver = hor
        return ver
    
    
    def draw_edge(self, img, info):
        ranges, edge_counts = info
        imgcopy = img.copy()

        for i, (range_coords, num_edges) in enumerate(zip(ranges, edge_counts)):
            x_min, y_min, x_max, y_max = range_coords

            cv2.rectangle(imgcopy, (x_min, y_min), (x_max, y_max), (0, 255, 0), 2)

            text = f'e: {num_edges}'
            cv2.putText(imgcopy, text, (x_min, y_min - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 0), 2)

        return imgcopy

    def darw_circle(self, img, circles):
        imgcopy = img.copy()
        for center, radius in circles:
            cv2.circle(imgcopy, center, radius, (0, 255, 0), 2)  
            cv2.circle(imgcopy, center, 2, (0, 0, 255), 3)  

        return imgcopy

    def draw_grid(self, img, step=100, color=(255, 255, 255), thickness=1, text_color=(0, 255, 0), font_scale=0.2):
        height, width = img.shape[:2]

        for y in range(0, height, step):
            cv2.line(img, (0, y), (width, y), color, thickness) 

        for x in range(0, width, step):
            cv2.line(img, (x, 0), (x, height), color, thickness) 

        for y in range(0, height, step):
            for x in range(0, width, step):
                cv2.putText(img, f"({x},{y})", (x + 5, y - 5), cv2.FONT_HERSHEY_SIMPLEX, font_scale, text_color, 1)

        return img
