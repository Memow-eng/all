#pragma once


#include "ros/ros.h"
#include <ros/package.h>
#include <shared_mutex>
#include <unordered_map>
#include <chrono>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <fstream>

#include "base/sys/ros/ros.hpp"
#include "base/sys/define/define.hpp"

#include "base/ptc/list/list.hpp"
#include "base/ptc/server/server.hpp"
#include "base/ptc/topic/topic.hpp"

#include "base/app/get_pos/get_pos.hpp"
#include "base/app/set_pos/set_pos.hpp"
#include "base/app/pos/pos_type.hpp"
#include "base/app/share_mem/share_mem.hpp"
#include "base/app/work/work.hpp"
#include "base/app/offboard/offboard.hpp"
#include "base/app/unlock/unlock.hpp"

#include "pos_control/pos/pos.hpp"

#include "path_plan/grid/grid.hpp"
#include "path_plan/avoid/avoid.hpp"

typedef pair<i64, i64> Point;

class create_get_path
{
    public:
        virtual vector<Point> get(const Point& start, const Point& goal, std::vector<std::vector<i64>>& grid) = 0;
        virtual ~create_get_path() {}
};


class path_use
{
    private:
        std::vector<f64> _size;
        f64 _grid_acc;
        // bool _obs_only_add;
        // u32 _update_obs_fre;
        // u32 _num;
    private:
        std::unique_ptr<create_get_path> _m;

        SHARE_MEM<POS_TYPE::XYZ> share_setpos;
        SHARE_MEM<POS_TYPE::XYZ> share_nowpos;

        POS_TYPE::XYZ _now_pos_data;
        POS_TYPE::XYZ _set_pos_data;

        u32 grid_x_now;
        u32 grid_y_now;

        u32 grid_x_set;
        u32 grid_y_set;

        create_grid_2d create_grid;

        avoid_set_pos avoid_set_pos_;
    public:
        path_use(create_get_path* methed, std::unordered_map<std::string, f64> k);
        vector<Point> get_path(const Point& start, const Point& goal, std::vector<std::vector<i64>>& grid);

        std::pair<pcl::PointCloud<pcl::PointXYZ>::Ptr, std::vector<std::vector<i64>>>  run();

        inline void update_grid(pcl::PointCloud<pcl::PointXYZ>::Ptr fil_data);

        inline void clear();

        template<create_grid_2d::GridMode mode>
        inline std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr> grid_trans_clouds_show(std::vector<std::vector<i64>> grid_points);
};

path_use::path_use(create_get_path* methed ,std::unordered_map<std::string, f64> k) : 
_m(methed), share_setpos("set_pos"), share_nowpos("now_pos"), create_grid(k)
{
    _size = { k["x_min"], k["x_max"], k["y_min"], k["y_max"] };
    _grid_acc = k["grid_acc"];
    // _obs_only_add = k["obs_only_add"];
    // _update_obs_fre = k["update_obs_fre"];
    // _grid_points = reset_grid();
    // _num = 0;
}

vector<Point> path_use::get_path(const Point& start, const Point& goal, std::vector<std::vector<i64>>& grid)
{
    return _m->get(start, goal, grid);
}

std::pair<pcl::PointCloud<pcl::PointXYZ>::Ptr, std::vector<std::vector<i64>>> path_use::run()
{
    auto grid_start = create_grid.get_grid_a_start(); 
    auto grid = grid_start.first;
    auto origin = grid_start.second; 

    _set_pos_data = *share_setpos.Get();
    _now_pos_data = *share_nowpos.Get();

    // _set_pos_data.x = 0.5;
    // _set_pos_data.y = 1.9;

    grid_x_now = static_cast<u32>((_now_pos_data.x - _size[0]) / _grid_acc);
    grid_y_now = static_cast<u32>((_now_pos_data.y - _size[2]) / _grid_acc);
    grid_x_set = static_cast<u32>((_set_pos_data.x - _size[0]) / _grid_acc);
    grid_y_set = static_cast<u32>((_set_pos_data.y - _size[2]) / _grid_acc);

    vector<Point> path = get_path({grid_x_now, grid_y_now}, {grid_x_set, grid_y_set}, grid);

    pcl::PointCloud<pcl::PointXYZ>::Ptr interp_cloud(new pcl::PointCloud<pcl::PointXYZ>);

    if (!path.empty())
    {
        // cout << "找到路径:" << endl;
        // for (const auto& p : path)
        //     cout << "(" << p.first << ", " << p.second << ") ";
        // cout << endl;

        f64 real_x, real_y;

        for (size_t i = 0; i < path.size() - 1; ++i)
        {
            Point p1 = path[i];
            Point p2 = path[i + 1];

            int diff_x = std::abs(static_cast<int>(p2.first) - static_cast<int>(p1.first));
            int diff_y = std::abs(static_cast<int>(p2.second) - static_cast<int>(p1.second));
            u32 steps = std::max(static_cast<u32>(diff_x), static_cast<u32>(diff_y));
            steps = std::max(steps, 1u);

            for (u32 j = 0; j <= steps; ++j)
            {
                f64 t = static_cast<f64>(j) / steps;

                f64 interp_grid_x = (1 - t) * p1.first + t * p2.first;
                f64 interp_grid_y = (1 - t) * p1.second + t * p2.second;


                real_x = (interp_grid_x - static_cast<f64>(origin.first)) * _grid_acc;
                real_y = (interp_grid_y - static_cast<f64>(origin.second)) * _grid_acc;

                interp_cloud->points.push_back(pcl::PointXYZ(real_x, real_y, 0));
            }
            if (i == 0) avoid_set_pos_.set_pos(real_x, real_y);
        }
    }

    interp_cloud->width = interp_cloud->points.size();
    interp_cloud->height = 1;
    interp_cloud->is_dense = true;


    return { interp_cloud, grid };
}


inline void path_use::update_grid(pcl::PointCloud<pcl::PointXYZ>::Ptr fil_data)
{
    create_grid.add_obs(fil_data);
}

inline void path_use::clear()
{
    create_grid.clear();
}


template<create_grid_2d::GridMode mode>
std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr> path_use::grid_trans_clouds_show(std::vector<std::vector<i64>> grid_points)
{
    return create_grid.grid_trans_clouds_show<mode>(grid_points);
}






