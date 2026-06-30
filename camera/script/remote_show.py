#!/usr/bin/env python3
# coding=utf-8

import os
import time
import subprocess
import numpy as np
import cv2
import zipfile
import io
import base64
import zlib


os.environ['QT_X11_NO_MITSHM'] = '1'
os.environ['GDK_SYNCHRONIZE'] = '1'

REMOTE_USER = "cwkj"
REMOTE_HOST = "192.168.0.100"
REMOTE_FILE = "/home/cwkj/catkin_ws/src/all/camera/temp/camera.zip"
LOCAL_FILE = "/home/huoshi/workspace/catkin_ws_cwkj/src/all/camera/temp/camera.zip"

last_mtime = 0

def fetch_image_zip():
    os.makedirs(os.path.dirname(LOCAL_FILE), exist_ok=True)
    cmd = [
        "rsync",
        "-az",  # 压缩+归档
        "--inplace",
        f"{REMOTE_USER}@{REMOTE_HOST}:{REMOTE_FILE}",
        LOCAL_FILE
    ]
    try:
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        return True
    except subprocess.CalledProcessError as e:
        print(f"[ERROR] rsync失败: {e}")
        return False

def load_npy_from_zip(zip_path):
    try:
        with zipfile.ZipFile(zip_path, 'r') as zip_ref:
            for name in zip_ref.namelist():
                if name.endswith('.b64.zlib'):
                    with zip_ref.open(name) as comp_file:
                        compressed_data = comp_file.read()
                        b64_data = zlib.decompress(compressed_data)
                        npy_data = base64.b64decode(b64_data)
                        npy_buffer = io.BytesIO(npy_data)
                        img = np.load(npy_buffer)
                        return img
        print(f"[WARN] 压缩包中未找到 .b64.zlib 文件: {zip_path}")
        return None
    except Exception as e:
        print(f"[ERROR] 解压并加载图像失败: {e}")
        return None

def show_image_loop(fps=30):
    global last_mtime
    tick_time = 1.0 / fps
    start_time = time.perf_counter()
    try:
        while True:
            

            if not fetch_image_zip():continue

            mtime = os.path.getmtime(LOCAL_FILE)

            if mtime == last_mtime:continue

            last_mtime = mtime

            img = load_npy_from_zip(LOCAL_FILE)
            if img is None:continue

            cv2.imshow("Remote Image (via rsync + zip)", img)
            key = cv2.waitKey(1)
            if key == ord('q') or key == 27:
                break

            elapsed = time.perf_counter() - start_time
            current_fps = 1.0 / elapsed if elapsed > 0 else float('inf')
            print(f"\r[INFO] 当前帧率: {current_fps:.2f} FPS 大小: {img.shape}", end='')
            start_time = time.perf_counter()

            time.sleep(tick_time)


    except KeyboardInterrupt:
        print("\n[INFO] 用户终止")

    finally:
        cv2.destroyAllWindows()

if __name__ == "__main__":
    show_image_loop(fps=2)
