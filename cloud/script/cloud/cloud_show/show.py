import rospy
import numpy as np
import matplotlib.pyplot as plt
from app_path import DelayTick
from base_msgs.msg import cloud_data
from matplotlib.font_manager import FontProperties
from app_path import share_mems
from dataclasses import dataclass
import io
import os
import zipfile
import zlib
import base64


@dataclass
class cloud_show:
    def __init__(self, **k):
        '''........参数..............................'''

        self.get_mode = k.get('get_mode', 'share_mem')


    
        '''......................................'''
        # if self.get_mode == 'topic':
        #     self.topic_name = k.get('topic_name', "cloud_data_voxel")
        #     self.max_buffer_size = k.get('max_buffer_size', 2000)
        #     rospy.Subscriber(self.topic_name, cloud_data, self.callback, queue_size=100)


        if self.get_mode == 'share_mem':
            self.share_buffer_size = k.get('share_buffer_size', 2000)
            self.get_share_buffer_size = k.get('get_share_buffer_size', 100)
            self.share_clouds = share_mems('clouds', buffer_size = 8 + 24 * self.share_buffer_size)
            self.share_clouds.create_buffer()


        self.tick = DelayTick()
        # self.buffer = []
        self.color = [0, 1, 0] 

        # self.topic_num = 0
        # self.last_id = -1

        self.font = FontProperties(fname='/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc') 
        self.share_nowpos = share_mems('now_pos')
        self.share_nowpos.create(size = 24)

        self.share_setpos = share_mems('set_pos')
        self.share_setpos.create(size=24)

        self.share_aimpos = share_mems('aim_pos')
        self.share_aimpos.create(size=24)

        '''...............PLT..........................................'''
        self.fig = plt.figure(figsize=(10, 8))
        self.ax = self.fig.add_subplot(111, projection='3d')

        self.scatter = self.ax.scatter([], [], [], s=1)
        '''...............PLT..........................................'''


    # def callback(self, data):
    #     point = [data.x, data.y, data.z] + self.color 
    #     self.buffer.append(point)


    #     if len(self.buffer) > self.max_buffer_size:
    #         self.buffer.pop(0)


    def get_clouds(self):
        return self.share_get_data()
    

    def check_black(self):
        while True:
            try:
                data = self.share_get_data()
                if len(data) != 0:
                    print("[INFO] get clouds OK")
                    break
            except: continue


    '''...............share_mem..........................................'''

    def share_get_data(self):
        clouds_data = self.share_clouds.read_data_buffer(24 * self.get_share_buffer_size)
        
        clouds_data = np.frombuffer(clouds_data, dtype=np.float64).reshape(self.get_share_buffer_size, 3)

        return clouds_data
    '''...............share_mem..........................................'''


    '''......\.........PLT..........................................'''
    def show_fps(self, clouds, fps=60):
        if clouds is None or len(clouds) == 0: return
        if self.tick.delay_tick(1 / fps) == 0: return
        self.tick.reset()

        if clouds.shape[1] < 6: # 没颜色时
            colors = np.full((len(clouds), 3), self.color)
        else:
            colors = clouds[:, 3:6]

        x = [point[0] for point in clouds]
        y = [point[1] for point in clouds]
        z = [point[2] for point in clouds]

        colors = np.array(colors)


        if hasattr(self, "scatter"):  self.scatter.remove()

        self.scatter = self.ax.scatter(x, y, z, s=10, c=colors, marker='o')

        self.ax.plot([0, 1], [0, 0], [0, 0], 'r', linewidth=1)  
        self.ax.plot([0, 0], [0, 1], [0, 0], 'g', linewidth=1)  
        self.ax.plot([0, 0], [0, 0], [0, 1], 'b', linewidth=1)

        self.ax.text(1, 0, 0, "X", color='red', fontsize=12, weight='bold')
        self.ax.text(0, 1, 0, "Y", color='green', fontsize=12, weight='bold')
        self.ax.text(0, 0, 1, "Z", color='blue', fontsize=12, weight='bold')

        plt.pause(0.0001)
    
    


    def save_clouds(self, clouds, filepath, fps=1):
        if clouds is None or len(clouds) == 0:return
        if self.tick.delay_tick(1 / fps) == 0:return
        self.tick.reset()

        try:
            npy_buffer = io.BytesIO()
            np.save(npy_buffer, clouds)
            npy_data = npy_buffer.getvalue()

            b64_encoded = base64.b64encode(npy_data)

            compressed_data = zlib.compress(b64_encoded, level=9)

            if not filepath.endswith('.zip'):
                filepath += '.zip'
            os.makedirs(os.path.dirname(filepath), exist_ok=True)

            with zipfile.ZipFile(filepath, mode='w', compression=zipfile.ZIP_STORED) as zf:
                zf.writestr('clouds_compressed.b64.zlib', compressed_data)
            # print("OK")

        except Exception as e:
            print(f"[ERROR] 保存压缩点云失败: {e}")

        
    def draw_text(self, text, x, y, z=0, color=[0, 1, 0], fontsize=10):
        if hasattr(self, "text_obj"):
            self.text_obj.remove()

        self.text_obj = self.ax.text(x, y, z, s=text, fontsize=fontsize, color=color, fontproperties=self.font)

    def draw_2d_rect(self, ul = [], dr = [], z = 0, color=[0, 1, 0]):
        x1, y1 = ul
        x2, y2 = dr


        x = [x1, x1, x2, x2, x1]
        y = [y1, y2, y2, y1, y1]
        z = [z, z, z, z, z]  

        self.ax.plot(x, y, z, color=color)

    def show_plane(self, mode = 'direct', pos = None):
        if mode == "direct":
            now_pos = self.share_nowpos.read_data(24)
            now_pos = self.share_nowpos.unpack_double_new(now_pos, 3)

        elif mode == 'external':
            if isinstance(pos, list): now_pos = np.array(pos, dtype=np.float32)
            else: now_pos = pos
            
        self.draw_text('飞机', now_pos[0], now_pos[1], now_pos[2], color=[1, 0, 1], fontsize=6)

    def add_path(self, clouds_pro):
        # 飞机目标位置
        set_pos = self.share_setpos.read_data(24)
        set_pos = self.share_setpos.unpack_double_new(set_pos, 3)

        # 实际飞行位置
        aim_pos = self.share_aimpos.read_data(24)
        aim_pos = self.share_aimpos.unpack_double_new(aim_pos, 3)

        cld_new = np.zeros((2, 7))
        cld_new[0, 0:3] = set_pos[0:3]  
        cld_new[0, 3:6] = [0, 0, 0]
        cld_new[0, 6] = 666

        cld_new[1, 0:3] = aim_pos[0:3]
        cld_new[1, 3:6] = [0.5, 0.5, 0.5]
        cld_new[1, 6] = 666

        try:
            result = np.vstack((clouds_pro, cld_new))
        except:
            result = cld_new

        return result
    
    def close(self):
        plt.close('all')
    '''....../.........PLT..........................................'''


