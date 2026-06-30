import numpy as np
from app_path import share_mems
from app_path import DelayTick
from app_path import share_mems, run_once



import sys
import os
script_dir = os.path.dirname(os.path.abspath(__file__))
base_app_path = os.path.abspath(os.path.join(script_dir, '../'))
sys.path.append(base_app_path)

from path_plan.avoid.set_pos import avoid_set_pos  
from path_plan.init.grid import create_grid_2d
from dataclasses import dataclass




@dataclass
class path_plan_method():
    def __init__(self, **k):

        '''..............................'''
        method = k.get("method", None)

        self.layers_obs = k.get("layers_obs", 1) # 障碍物扩展多少层

        self.size = k.get("size", (-2, 6, -1, 4)) # 地图大小

        self.grid_acc = k.get("grid_acc", 0.05) # 网格精度

        self.obs_only_add = k.get("obs_only_add", 0) # 0:障碍物实时刷新 1：只添加，不删除

        self.update_obs_fre = k.get("update_obs_fre", 1) # 障碍物刷新频率(每次几次循环删除)

        self.show_mode = k.get("show_mode", 0) # 0:不显示路径， 1：显示路径 2：显示路径和障碍物 3:显示网格 4： 显示网格+路径

        # self.is_clouds_simp = k.get("is_clouds_simp", 0) # 是否对点云进行简化

        '''..............................'''
        self.share_nowpos = share_mems('now_pos')
        self.share_nowpos.create(size = 24)

        self.share_setpos = share_mems('set_pos')
        self.share_setpos.create(size=24)

        self.grid = create_grid_2d(size = self.size, 
                                grid_acc = self.grid_acc, 
                                obs_only_add = self.obs_only_add,
                                update_obs_fre = self.update_obs_fre,
                                layers_obs = self.layers_obs)
        
        

        self.set_pos_ = avoid_set_pos()

        self.run_once = run_once

        self.start = []

        self.planner = method


        self.tick = DelayTick()
        
        self.new_cloud = np.array([[0, 0, 0]] * 2)  
        self.grid_cloud_data = np.array([[0, 0, 0]] * 2) 



    def get_grid(self, cs, h=0):
        data, obs = self.grid.add(cs, h) 

        x_vals = np.unique(data[:, 0])  
        y_vals = np.unique(data[:, 1])

        grid_data = np.zeros((len(y_vals), len(x_vals)), dtype=int)

        x_indices = np.searchsorted(x_vals, data[:, 0])
        y_indices = np.searchsorted(y_vals, data[:, 1])

        grid_data[y_indices, x_indices] = obs  

        all_grid = grid_data.tolist() # 实际用于避障的网格。转化后快很多

        self.run_once.run('get_grid_start', lambda: (
            setattr(self, 'x_start_idx', np.searchsorted(x_vals, 0) if 0 in x_vals else None),
            setattr(self, 'y_start_idx', np.searchsorted(y_vals, 0) if 0 in y_vals else None),
            setattr(self, 'start', np.array([(self.x_start_idx, self.y_start_idx)]) if self.x_start_idx is not None and self.y_start_idx is not None else np.array([])),
            
            # print("start:", self.start)
        ))

        if self.show_mode == 3 or self.show_mode == 4:
            grid_array = np.array(all_grid) 

            ones_only = grid_array == 1 

            indices = np.column_stack(np.where(ones_only))

            grid_cloud = np.array([(x_vals[idx[1]], y_vals[idx[0]], 0) for idx in indices])
        else:
            grid_cloud = []

        return all_grid, grid_cloud

    def run(self, clouds_pro, fps = 3, h = 0):
        if self.tick.delay_tick(1 / fps) is 0: 
            if self.show_mode is 2: clouds_pro = np.vstack((self.new_cloud, clouds_pro))
            elif self.show_mode is 1: clouds_pro = self.new_cloud
            elif self.show_mode is 3: clouds_pro = self.grid_cloud_data
            elif self.show_mode is 4: 
                try: clouds_pro = np.vstack((self.grid_cloud_data, self.new_cloud))
                except: clouds_pro = self.new_cloud

            return clouds_pro
        self.tick.reset()

        all_grid, grid_cloud = self.get_grid(clouds_pro, h)

        # print(self.start)


        now_pos = self.share_nowpos.read_data(24)
        now_pos = self.share_nowpos.unpack_double_new(now_pos, 3)
        set_pos = self.share_setpos.read_data(24)
        set_pos = self.share_setpos.unpack_double_new(set_pos, 3)

        # print(now_pos, set_pos)

        # now_pos = (0, 2)
        # set_pos = (0, 3)

        now_x_1 = int(np.round((now_pos[1]) / self.grid_acc)) + self.start[0][1]
        now_y_1 = int(np.round((now_pos[0]) / self.grid_acc)) + self.start[0][0]
        
        set_x_1 = int(np.round((set_pos[1]) / self.grid_acc)) + self.start[0][1]
        set_y_1 = int(np.round((set_pos[0]) / self.grid_acc)) + self.start[0][0]



        self.planner.updata_start_goal((now_x_1, now_y_1), (set_x_1, set_y_1))
        self.planner.update_grid(all_grid)
        optimized_path = self.planner.get_path()

        obs_clouds = []
        if optimized_path:
            for i in range(len(optimized_path) - 1):
                p1 = optimized_path[i]
                p2 = optimized_path[i + 1]

                steps = max(abs(p2[0] - p1[0]), abs(p2[1] - p1[1])) 
                steps = max(steps, 1) 

                for j in range(steps + 1):
                    t = j / steps
                    p_x = (1 - t) * p1[1] + t * p2[1]
                    p_y = (1 - t) * p1[0] + t * p2[0]

                    p_x = (p_x - self.start[0][0]) * self.grid_acc
                    p_y = (p_y - self.start[0][1]) * self.grid_acc

                    # 需要显示路径时
                    if self.show_mode in {1, 2, 4}:  obs_clouds.append([p_x, p_y, 0])
                if i == 0:
                    # print(p_x, p_y)
                    self.set_pos_.set_pos((p_x, p_y))

        if self.show_mode in {1, 2, 4}: 
            self.new_cloud = np.array(obs_clouds)
        if self.show_mode in {3, 4}: 
            self.grid_cloud_data = np.array(grid_cloud)

        if self.show_mode is 2: clouds_pro = np.vstack((self.new_cloud, clouds_pro))
        elif self.show_mode is 1: clouds_pro = self.new_cloud
        elif self.show_mode is 3: clouds_pro = self.grid_cloud_data
        elif self.show_mode is 4: 
            try: clouds_pro = np.vstack((self.grid_cloud_data, self.new_cloud))
            except: clouds_pro = self.new_cloud
        return clouds_pro




        