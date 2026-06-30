import numpy as np
from sklearn.cluster import DBSCAN
import matplotlib.colors as mcolors
from app_path import share_mems
from scipy.spatial import cKDTree
import time



share_nowpos = share_mems('now_pos')
share_nowpos.create(size = 24)

class cl_all():
    '''
        cld: xyz 数据(n 个, 3, 1)
    '''
    @staticmethod
    def cloud_collision(cloud_data, wheel = 0.3, step = 0.1, is_out_all = 0): 
        # start_time = time.perf_counter()

        now_pos = share_nowpos.read_data(24)  
        now_pos = share_nowpos.unpack_double_new(now_pos, 3) 

        cloud_data = np.asarray(cloud_data, dtype=np.float32, order='C') 

        right = np.array([1, 0, 0]) 
        up = np.array([0, 1, 0])

        vertices = cloud_data[:, None, :3] + wheel * np.array([
            right + up, 
            -right + up, 
            -right - up,
            right - up  
        ]) 

        cld_new = []
        for vertex_set in vertices:
            for i in range(4): 
                start, end = vertex_set[i], vertex_set[(i + 1) % 4]
                delta = end - start
                length = np.linalg.norm(delta)

                if length > 1e-6: 
                    steps = np.arange(0, length + step, step)
                    points = start + (delta / length) * steps[:, None]
                    cld_new.extend(points)  

        # end_time = time.perf_counter()
        # print(f"laserscan_get 执行时间: {end_time - start_time:.6f} 秒")

        return np.vstack((cloud_data, cld_new)) if is_out_all else cld_new    


    # def cloud_seg(cloud_data, **k):
    #     eps = k.get('eps', 0.3)
    #     min_samples = k.get('min_samples', 2)
    #     change_color = k.get('change_color', True)

    #     cld = np.asarray(cld, dtype=np.float32, order='C')

    #     label_groups = {}

    #     try:
    #         xyz = cld[:, :3]
    #     except:
    #         return cld, label_groups
        

    #     pgb = cld[:, 3:6] if cld.shape[1] >= 6 else None

    #     db = DBSCAN(eps=eps, min_samples=min_samples, n_jobs=-1)
    #     labels = db.fit_predict(xyz).astype(np.int32)

    #     if change_color:
    #         unique_labels, label_inverse = np.unique(labels, return_inverse=True)
    #         num_clusters = len(unique_labels) - (1 if -1 in labels else 0)
            
    #         if num_clusters > 0:
    #             hues = np.linspace(0, 1, num_clusters, endpoint=False).reshape(-1, 1)
    #             hsv_colors = np.hstack((hues, np.ones((num_clusters, 2))))
    #             cluster_colors = mcolors.hsv_to_rgb(hsv_colors)
                
    #             color_lut = np.zeros((len(unique_labels), 3))
    #             valid_mask = unique_labels != -1
    #             color_lut[valid_mask] = cluster_colors
    #             new_colors = color_lut[label_inverse]
    #         else:
    #             new_colors = np.zeros_like(xyz)
    #     else:
    #         new_colors = pgb[:, :3] if pgb is not None else np.zeros_like(xyz)

    #     cld_new = np.empty((len(xyz), 7), dtype=np.float32)
    #     cld_new[:, :3] = xyz
    #     cld_new[:, 3:6] = new_colors
    #     cld_new[:, 6] = labels

    #     sorted_idx = np.argsort(labels)
    #     sorted_labels = labels[sorted_idx]
    #     unique_labels, counts = np.unique(sorted_labels, return_counts=True)
        
        
    #     if len(counts) > 0:
    #         split_points = np.cumsum(counts)[:-1]
    #         clusters = np.split(sorted_idx, split_points)
            
    #         for label, cluster_indices in zip(unique_labels, clusters):
    #             points = cld_new[cluster_indices]
    #             centroid = np.mean(points[:, :3], axis=0) if label != -1 else None
    #             label_groups[label] = {
    #                 'points': points,
    #                 'centroid': centroid
    #             }

    #     return cld_new, label_groups



    # def limit_z(cloud_data, **k):
    #     z_limit = k.get('z_limit', (-1, 1))
    #     now_pos = share_nowpos.read_data(24)
    #     now_pos = share_nowpos.unpack_double(now_pos, 3)
    #     now_pos = np.array(now_pos, dtype=np.float32)

    #     return [point for point in cld if z_limit[0] + now_pos[2] <= point[2] <= z_limit[1] + now_pos[2]]

