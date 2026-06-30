#!/usr/bin/env python3
# coding=utf-8

import os
import time
import subprocess
import numpy as np
import matplotlib.pyplot as plt
import zipfile
import io
import base64
import zlib



REMOTE_USER = "cwkj"
REMOTE_HOST = "192.168.4.44"

REMOTE_FILE = "/home/cwkj/catkin_ws/src/all/cloud/temp/clouds.zip"
LOCAL_FILE = "/home/huoshi/workspace/catkin_ws_cwkj/src/all/cloud/temp/clouds.zip"

def fetch_cloud_file():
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



def load_clouds_from_zip(zip_path):
    try:
        with zipfile.ZipFile(zip_path, 'r') as zip_ref:
            for name in zip_ref.namelist():
                if name.endswith('.b64.zlib'):
                    with zip_ref.open(name) as comp_file:
                        compressed_data = comp_file.read()
                        b64_data = zlib.decompress(compressed_data)
                        npy_data = base64.b64decode(b64_data)
                        npy_buffer = io.BytesIO(npy_data)
                        clouds = np.load(npy_buffer)
                        return clouds
        print(f"[WARN] 压缩包中未找到 .b64.zlib 文件: {zip_path}")
        return None
    except Exception as e:
        print(f"[ERROR] 解压或加载失败: {e}")
        return None

def show_cloud(fps=5):
    plt.ion()
    fig = plt.figure(figsize=(10, 8))
    ax = fig.add_subplot(111, projection='3d')

    color_default = [0, 1, 0]
    tick_time = 1.0 / fps
    start_time = time.perf_counter()

    try:
        while True:

            if not fetch_cloud_file():continue

            clouds = load_clouds_from_zip(LOCAL_FILE)
            if clouds is None:continue

            if clouds.ndim != 2 or clouds.shape[1] < 3:continue

            x, y, z = clouds[:, 0], clouds[:, 1], clouds[:, 2]
            colors = clouds[:, 3:6] if clouds.shape[1] >= 6 else np.full((len(clouds), 3), color_default)

            ax.clear()
            ax.scatter(x, y, z, s=10, c=colors, marker='o')

            # 坐标轴
            ax.plot([0, 1], [0, 0], [0, 0], 'r', linewidth=1)
            ax.plot([0, 0], [0, 1], [0, 0], 'g', linewidth=1)
            ax.plot([0, 0], [0, 0], [0, 1], 'b', linewidth=1)

            ax.text(1, 0, 0, "X", color='red', fontsize=12, weight='bold')
            ax.text(0, 1, 0, "Y", color='green', fontsize=12, weight='bold')
            ax.text(0, 0, 1, "Z", color='blue', fontsize=12, weight='bold')

            ax.set_xlabel('X')
            ax.set_ylabel('Y')
            ax.set_zlabel('Z')
            ax.set_title('Remote Compressed Point Cloud (rsync + ZIP)')

            plt.draw()
            plt.pause(0.001)

            elapsed = time.perf_counter() - start_time
            current_fps = 1.0 / elapsed if elapsed > 0 else float('inf')
            print(f"\r[INFO] 当前帧率: {current_fps:.2f}", end='')
            start_time = time.perf_counter()

            time.sleep(tick_time)

    except KeyboardInterrupt:
        print("\n[INFO] 用户终止")

if __name__ == "__main__":
    show_cloud(fps=10)
