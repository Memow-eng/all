#pragma once

#include <iostream>
#include <vector>
#include <queue>
#include <cmath>
#include <limits>
#include <algorithm>
#include "base/sys/define/define.hpp"
#include "path_plan/create_plan/create.hpp"


using namespace std;

struct Node 
{
    f64 f;
    Point pt;
    bool operator>(const Node &other) const
    {
        return f > other.f;
    }
};

class LazyThetaSAndVFF2D : public create_get_path
{
    public:
        LazyThetaSAndVFF2D(f64 k_repel = 0.5, i64 d_max = 3);
        inline void updateStartGoal(const Point& start, const Point& goal);
        void updateGrid(const vector<vector<i64>>& new_grid);
        vector<Point> getPath();
    private:
        vector<vector<i64>> grid;
        i64 rows, cols;
        Point start, goal;
        vector<vector<bool>> closed;
        priority_queue<Node, vector<Node>, greater<Node>> open_set;
        vector<vector<Point>> came_from;
        vector<vector<f64>> g_score;
        vector<vector<f64>> f_score;
        f64 k_repel;
        i64 d_max;
        vector<vector<f64>> repulsion_grid;
        inline f64 distanceBetween(const Point &a, const Point &b) const;
        inline f64 heuristic(const Point &node) const;
        void precomputeRepulsionGrid();
        void initialize();
        vector<Point> reconstructPath(Point current);
        vector<Point> getNeighbors(const Point &node) const;
        bool isLineOfSight(const Point &s, const Point &e) const;
        vector<Point> lazyThetaStar();
        vector<Point> optimizePath(const vector<Point>& path);

        vector<Point> get(const Point& start, const Point& goal, std::vector<std::vector<i64>>& grid) override;
};

LazyThetaSAndVFF2D::LazyThetaSAndVFF2D(f64 k_repel, i64 d_max)
    : k_repel(k_repel), d_max(d_max), rows(0), cols(0)
{}

inline void LazyThetaSAndVFF2D::updateStartGoal(const Point& start, const Point& goal)
{
    this->start = start;
    this->goal = goal;
}

void LazyThetaSAndVFF2D::updateGrid(const vector<vector<i64>>& new_grid)
{
    if(!grid.empty() && grid == new_grid) return;
    grid = new_grid;
    rows = grid.size();
    cols = (rows > 0 ? grid[0].size() : 0);
    closed.assign(rows, vector<bool>(cols, false));
    open_set = priority_queue<Node, vector<Node>, greater<Node>>();
    came_from.assign(rows, vector<Point>(cols, {-1, -1}));
    g_score.assign(rows, vector<f64>(cols, numeric_limits<f64>::infinity()));
    f_score.assign(rows, vector<f64>(cols, numeric_limits<f64>::infinity()));
    precomputeRepulsionGrid();
    initialize();
}

vector<Point> LazyThetaSAndVFF2D::getPath()
{
    vector<Point> path = lazyThetaStar();
    if(!path.empty()) path = optimizePath(path);
    return path;
}

inline f64 LazyThetaSAndVFF2D::distanceBetween(const Point &a, const Point &b) const
{
    return hypot(a.first - b.first, a.second - b.second);
}

inline f64 LazyThetaSAndVFF2D::heuristic(const Point &node) const
{
    return hypot(node.first - goal.first, node.second - goal.second);
}

void LazyThetaSAndVFF2D::precomputeRepulsionGrid()
{
    repulsion_grid.assign(rows, vector<f64>(cols, 0.0));
    vector<vector<f64>> weight_matrix(2 * d_max + 1, vector<f64>(2 * d_max + 1, 0.0));
    for(i64 dx = -d_max; dx <= d_max; ++dx)
    {
        for(i64 dy = -d_max; dy <= d_max; ++dy)
        {
            f64 dist = sqrt(dx * dx + dy * dy);
            if(dist > 0 && dist <= d_max) weight_matrix[dx + d_max][dy + d_max] = k_repel / (dist * dist);
        }
    }
    for(i64 i = 0; i < rows; ++i)
    {
        for(i64 j = 0; j < cols; ++j)
        {
            f64 sum = 0.0;
            for(i64 dx = -d_max; dx <= d_max; ++dx)
            {
                for(i64 dy = -d_max; dy <= d_max; ++dy)
                {
                    i64 ni = i + dx;
                    i64 nj = j + dy;
                    if(ni >= 0 && ni < rows && nj >= 0 && nj < cols) sum += grid[ni][nj] * weight_matrix[dx + d_max][dy + d_max];
                }
            }
            repulsion_grid[i][j] = sum;
        }
    }
}

void LazyThetaSAndVFF2D::initialize()
{
    g_score[start.first][start.second] = 0.0;
    f_score[start.first][start.second] = heuristic(start);
    open_set.push({f_score[start.first][start.second], start});
    came_from[start.first][start.second] = {-1, -1};
}

vector<Point> LazyThetaSAndVFF2D::reconstructPath(Point current)
{
    vector<Point> path;
    while(current.first != -1)
    {
        path.push_back(current);
        current = came_from[current.first][current.second];
    }
    reverse(path.begin(), path.end());
    return path;
}

vector<Point> LazyThetaSAndVFF2D::getNeighbors(const Point &node) const
{
    vector<Point> neighbors;
    static const vector<Point> directions = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for(const auto &d : directions)
    {
        i64 nx = node.first + d.first;
        i64 ny = node.second + d.second;
        if(nx >= 0 && nx < rows && ny >= 0 && ny < cols && grid[nx][ny] == 0) neighbors.push_back({nx, ny});

    }
    return neighbors;
}

bool LazyThetaSAndVFF2D::isLineOfSight(const Point &s, const Point &e) const
{
    i64 x0 = s.first, y0 = s.second;
    i64 x1 = e.first, y1 = e.second;
    i64 dx = abs(x1 - x0), dy = abs(y1 - y0);
    i64 sx = (x0 < x1) ? 1 : -1, sy = (y0 < y1) ? 1 : -1;
    i64 err = dx - dy;
    i64 cx = x0, cy = y0;
    while(true)
    {
        if(grid[cx][cy] == 1) return false;
        if(cx == x1 && cy == y1) break;
        i64 e2 = 2 * err;
        if(e2 > -dy)
        {
            err -= dy;
            cx += sx;
        }
        if(e2 < dx)
        {
            err += dx;
            cy += sy;
        }
    }
    return true;
}

vector<Point> LazyThetaSAndVFF2D::lazyThetaStar()
{
    while(!open_set.empty())
    {
        Node current_node = open_set.top();
        open_set.pop();
        Point current = current_node.pt;
        if(closed[current.first][current.second]) continue;
        closed[current.first][current.second] = true;
        if(current == goal) return reconstructPath(current);
        Point parent = came_from[current.first][current.second];
        if(parent.first != -1 && !isLineOfSight(parent, current))
        {
            f64 min_g = numeric_limits<f64>::infinity();
            Point best_parent = {-1, -1};
            for(const auto &nbr : getNeighbors(current))
            {
                if(closed[nbr.first][nbr.second] && isLineOfSight(nbr, current))
                {
                    f64 tentative_g = g_score[nbr.first][nbr.second] + distanceBetween(nbr, current);
                    if(tentative_g < min_g)
                    {
                        min_g = tentative_g;
                        best_parent = nbr;
                    }
                }
            }
            if(best_parent.first != -1)
            {
                came_from[current.first][current.second] = best_parent;
                g_score[current.first][current.second] = min_g;
                f_score[current.first][current.second] = min_g + heuristic(current);
                open_set.push({f_score[current.first][current.second], current});
                continue;
            }
        }
        for(const auto &neighbor : getNeighbors(current))
        {
            if(closed[neighbor.first][neighbor.second]) continue;
            f64 tentative_g;
            if(parent.first != -1 && isLineOfSight(parent, neighbor)) tentative_g = g_score[parent.first][parent.second] + distanceBetween(parent, neighbor);
            else tentative_g = g_score[current.first][current.second] + distanceBetween(current, neighbor);
            tentative_g += repulsion_grid[neighbor.first][neighbor.second];
            if(tentative_g < g_score[neighbor.first][neighbor.second])
            {
                came_from[neighbor.first][neighbor.second] = (parent.first != -1 && isLineOfSight(parent, neighbor)) ? parent : current;
                g_score[neighbor.first][neighbor.second] = tentative_g;
                f_score[neighbor.first][neighbor.second] = tentative_g + heuristic(neighbor);
                open_set.push({f_score[neighbor.first][neighbor.second], neighbor});
            }
        }
    }
    return vector<Point>();
}

vector<Point> LazyThetaSAndVFF2D::optimizePath(const vector<Point>& path)
{
    if(path.empty()) return {};

    vector<Point> optimized;
    optimized.push_back(path[0]);
    size_t current_index = 0;
    while(current_index < path.size() - 1)
    {
        size_t best_index = current_index + 1;
        f64 best_repulsion = repulsion_grid[path[best_index].first][path[best_index].second];
        bool found = false;
        for(size_t i = current_index + 1; i < path.size(); ++i)
        {
            if(isLineOfSight(optimized.back(), path[i]))
            {
                f64 rep = repulsion_grid[path[i].first][path[i].second];
                if(rep < best_repulsion)
                {
                    best_repulsion = rep;
                    best_index = i;
                    found = true;
                }
            }
        }
        if(!found) best_index = current_index + 1;
        optimized.push_back(path[best_index]);
        current_index = best_index;
    }
    return optimized;
}

vector<Point> LazyThetaSAndVFF2D::get(const Point& start, const Point& goal, std::vector<std::vector<i64>>& grid)
{
    updateStartGoal(start, goal);
    updateGrid(grid);

    return getPath();
}


create_get_path* use_LazyThetaSAndVFF2D(f64 k_repel = 0.5, i64 d_max = 3)
{
    return new LazyThetaSAndVFF2D(k_repel, d_max);
}

