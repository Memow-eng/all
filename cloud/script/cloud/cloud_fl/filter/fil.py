
import open3d as o3d
import numpy as np
from app_path import share_mems

class cloud_fl_mode:
    def __init__ (self):
        self.share_nowpos = share_mems('now_pos')
        self.share_nowpos.create(size = 24)

    def filter_voxel(self, cloud_data, voxel_size):
        pcd = o3d.geometry.PointCloud()
        pcd.points = o3d.utility.Vector3dVector(cloud_data)
        pcd = pcd.voxel_down_sample(voxel_size)
        return np.asarray(pcd.points)
    


    def filter_range(self, cloud_data, min_bound, max_bound):
        mask = np.all((cloud_data >= min_bound) & (cloud_data <= max_bound), axis=1)
        return cloud_data[mask]
    


    def filter_plane(self, cloud_data, r = 0.1):
        now_pos = self.share_nowpos.read_data(24)
        now_pos = self.share_nowpos.unpack_double(now_pos, 3)
        now_pos = np.array(now_pos, dtype=np.float32)

        cloud_data = np.array(cloud_data)

        distances = np.linalg.norm(cloud_data[:, :3] - now_pos, axis=1)

        filtered_cloud = cloud_data[distances >= r]


        return filtered_cloud


    def limit_z(self, cloud_data, z_limit):
        now_pos = self.share_nowpos.read_data(24)
        now_pos = self.share_nowpos.unpack_double(now_pos, 3)

        mask = (z_limit[0] + now_pos[2] <= cloud_data[:, 2]) & (cloud_data[:, 2] <= z_limit[1] + now_pos[2])

        return cloud_data[mask] 












