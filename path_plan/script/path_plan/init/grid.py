import numpy as np
import json
from dataclasses import dataclass


@dataclass
class create_grid_2d():
    def __init__(self, **k):

        self.size = k.get("size", (-1, 7, -1, 4))
        self.grid_acc = k.get("grid_acc", 0.2)
        # self.have_color = k.get("have_color", 1)

        # self.is_out_all = k.get("is_out_all", 0)

        # self.show_safe = k.get("show_safe", 1)
        self.obs_only_add = k.get("obs_only_add", 0)
        self.update_obs_fre = k.get("update_obs_fre", 2)

        self.layers_obs = k.get("layers_obs", 3) # 障碍物扩展多少层

        self.grid_points = self.reset_grid()

        # self.clouds = []

        self.num = 0

        

    def reset_grid(self):
        x_vals = np.round(np.arange(self.size[0], self.size[1] + self.grid_acc, self.grid_acc), 2)
        y_vals = np.round(np.arange(self.size[2], self.size[3] + self.grid_acc, self.grid_acc), 2)

        x_grid, y_grid = np.meshgrid(x_vals, y_vals)

        cost = np.int32(0)
        
        grid_points = {(x, y): cost for x, y in zip(x_grid.flatten(), y_grid.flatten())}

        return grid_points

    def cycles(self, n):
        self.num += 1
        if self.num >= n:
            self.num = 0
            return 1
        else: return 0


    def create_obs(self, cs):
        if self.obs_only_add == 0 and self.cycles(self.update_obs_fre): self.grid_points = self.reset_grid()

        cost = np.int32(1)

        base_x = np.round(np.floor(cs[:, 0] / self.grid_acc) * self.grid_acc, 2)
        base_y = np.round(np.floor(cs[:, 1] / self.grid_acc) * self.grid_acc, 2)

        valid_mask = (self.size[0] <= base_x) & (base_x <= self.size[1]) & (self.size[0] <= base_y) & (base_y <= self.size[1])
        
        base_x, base_y = base_x[valid_mask], base_y[valid_mask]

        offset = np.arange(-self.layers_obs , self.layers_obs  + 1) * self.grid_acc
        dx, dy = np.meshgrid(offset, offset) 
        dx, dy = dx.flatten(), dy.flatten() 

        obs_x = base_x[:, None] + dx  
        obs_y = base_y[:, None] + dy 

        valid_mask = (self.size[0] <= obs_x) & (obs_x <= self.size[1]) & (self.size[0] <= obs_y) & (obs_y <= self.size[1])

        obs_x, obs_y = obs_x[valid_mask], obs_y[valid_mask]

        # self.grid_points.update({(x, y): (cost) for x, y in zip(obs_x, obs_y)})

        for x, y in zip(obs_x, obs_y):
            if (x, y) in self.grid_points:
                self.grid_points[(x, y)] = cost
                
    def add(self, cs, h=0):
        self.create_obs(cs)

        points = np.array(list(self.grid_points.keys())) 
        values = np.array(list(self.grid_points.values()))  # cost

        return points, values


