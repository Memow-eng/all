import heapq
import math
from dataclasses import dataclass
import numpy as np
import scipy.ndimage
from cachetools import cached, TTLCache


@dataclass
class Lazy_ThetaS_and_VFF_2d:
    def __init__(self, **k):
        self.grid = None 
        self.start = None
        self.goal = None
        self.rows =  None
        self.cols = None

        self.open_set = [] # 待搜索点  heapq 实现
        self.came_from = {} # 记录从哪个点过来

        self.g_score = {} 
        self.f_score = {}

        self.k_repel = k.get('k_repel', 0.5) # 斥力系数
        self.d_max = k.get('d_max', 3) # 排斥力最大距离
        self.repulsion_grid = None  


    def updata_start_goal(self, start, goal):
        self.start = start
        self.goal = goal
        

    def update_grid(self, new_grid):
        if self.grid is not None and self.grid == new_grid:  return
        
        self.grid = new_grid
        self.rows = len(new_grid)
        self.cols = len(new_grid[0]) if self.rows > 0 else 0


        self.open_set.clear()
        self.came_from.clear()
        self.g_score.clear()
        self.f_score.clear()
        
        self.precompute_repulsion_grid()  

        self.initialize()


    def precompute_repulsion_grid(self):
        if self.grid is None: return

        grid_np = np.array(self.grid, dtype=np.float32)

        x, y = np.meshgrid(np.arange(-self.d_max, self.d_max + 1), np.arange(-self.d_max, self.d_max + 1), indexing="ij")
        distance = np.sqrt(x**2 + y**2) 
        mask = (distance > 0) & (distance <= self.d_max)  
        weight_matrix = np.zeros_like(distance)
        weight_matrix[mask] = self.k_repel / (distance[mask] ** 2)  

        repulsion_grid = scipy.ndimage.convolve(grid_np, weight_matrix, mode='constant', cval=0.0)

        self.repulsion_grid = repulsion_grid.tolist()





    def initialize(self):
        heapq.heappush(self.open_set, (0, self.start))
        self.g_score[self.start] = 0
        self.f_score[self.start] = self.heuristic(self.start)
        self.came_from[self.start] = None


    def heuristic(self, node):
        return math.hypot(node[0] - self.goal[0], node[1] - self.goal[1])



    def reconstruct_path(self, current):
        path = []
        while current is not None:
            path.append(current)
            current = self.came_from.get(current, None)
        return path[::-1]

    
    # 邻居
    def get_neighbors(self, node):
        neighbors = []
        directions = [(-1, 0), (1, 0), (0, -1), (0, 1)]
        for dx, dy in directions:
            x = node[0] + dx
            y = node[1] + dy
            if 0 <= x < self.rows and 0 <= y < self.cols:
                if self.grid[x][y] == 0:
                    neighbors.append((x, y))
        return neighbors

    def distance(self, a, b):
        return math.hypot(a[0] - b[0], a[1] - b[1])

    def is_line_of_sight(self, start, end):
        x0, y0 = start
        x1, y1 = end

        dx = abs(x1 - x0)
        dy = abs(y1 - y0)
        sx = 1 if x0 < x1 else -1
        sy = 1 if y0 < y1 else -1
        err = dx - dy

        current_x, current_y = x0, y0

        while True:
            if self.grid[current_x][current_y] == 1: return False
            if current_x == x1 and current_y == y1: break
            e2 = 2 * err
            if e2 > -dy:
                err -= dy
                current_x += sx
            if e2 < dx:
                err += dx
                current_y += sy

        return True


    def lazy_theta_star(self):
        closed_set = set()

        while self.open_set:
            current_f, current = heapq.heappop(self.open_set)

            if current == self.goal:
                return self.reconstruct_path(current)

            if current in closed_set:
                continue
            closed_set.add(current)

            parent = self.came_from.get(current, None)
            if parent is not None:
                if not self.is_line_of_sight(parent, current):
                    min_g = float('inf')
                    best_parent = None
                    for node in self.g_score:
                        if node == current or node not in closed_set:
                            continue
                        if self.is_line_of_sight(node, current):
                            tentative_g = self.g_score[node] + self.distance(node, current)
                            if tentative_g < min_g:
                                min_g = tentative_g
                                best_parent = node
                    if best_parent is not None:
                        self.came_from[current] = best_parent
                        self.g_score[current] = min_g
                        self.f_score[current] = min_g + self.heuristic(current)
                        heapq.heappush(self.open_set, (self.f_score[current], current))
                        continue

            for neighbor in self.get_neighbors(current):
                if neighbor in closed_set:
                    continue

                parent = self.came_from.get(current, None)
                if parent is not None and self.is_line_of_sight(parent, neighbor):
                    tentative_g = self.g_score[parent] + self.distance(parent, neighbor)
                else:
                    tentative_g = self.g_score[current] + self.distance(current, neighbor)

                tentative_g += self.repulsion_grid[neighbor[0]][neighbor[1]]

                if neighbor not in self.g_score or tentative_g < self.g_score[neighbor]:
                    self.came_from[neighbor] = parent if (parent is not None and self.is_line_of_sight(parent, neighbor)) else current
                    self.g_score[neighbor] = tentative_g
                    self.f_score[neighbor] = tentative_g + self.heuristic(neighbor)
                    heapq.heappush(self.open_set, (self.f_score[neighbor], neighbor))

        return None


    def optimize_path(self, path):
        if not path: return []

        optimized = [path[0]]
        current_index = 0

        while current_index < len(path) - 1:
            remaining_path = path[current_index + 1:]
            nodes = np.array(remaining_path)

            line_of_sight_mask = np.array([self.is_line_of_sight(optimized[-1], tuple(n)) for n in nodes])

            repulsion_values = np.array([self.repulsion_grid[n[0]][n[1]] for n in nodes])

            valid_nodes = nodes[line_of_sight_mask]
            valid_repulsion = repulsion_values[line_of_sight_mask]

            if valid_nodes.size > 0:
                best_index = np.argmin(valid_repulsion)
                best_node = valid_nodes[best_index]

                optimized.append(tuple(best_node))
                current_index = path.index(tuple(best_node)) 
            else:
                optimized.append(path[current_index + 1])
                current_index += 1

        return optimized



    def get_path(self):
        path = self.lazy_theta_star()
        if path is not None: path = self.optimize_path(path)
        return path
    





    