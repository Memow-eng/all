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

#include <pcl/point_cloud.h>
#include <pcl/point_types.h>


#include "pos_control/pos/pos.hpp"


/*.............create_grid_2d..................................................................*/


class create_grid_2d 
{
    private:
        std::vector<f64> _size;
        f64 _grid_acc;
        bool _obs_only_add;
        u32 _update_obs_fre;
        u32 _num;

        std::vector<std::vector<i64>> _grid_points;

    private:
        bool cycles(u32 n);

    public:
        enum class GridMode
        {
            ALL,
            ZERO,
            ONE
        };
    public:
        create_grid_2d(std::unordered_map<std::string, f64> k);
        std::vector<std::vector<i64>> reset_grid();

        template<create_grid_2d::GridMode mode>
        std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr> grid_trans_clouds_show(std::vector<std::vector<i64>> grid_points);

        
        void add_obs(pcl::PointCloud<pcl::PointXYZ>::Ptr xyz);

        void clear();

        std::pair<std::vector<std::vector<i64>>, std::pair<u32, u32>> get_grid_a_start();

        void save_grid_as_csv(const std::string& filename);

};

create_grid_2d::create_grid_2d(std::unordered_map<std::string, f64> k)
{
    _size = { k["x_min"], k["x_max"], k["y_min"], k["y_max"] };
    _grid_acc = k["grid_acc"];
    _obs_only_add = k["obs_only_add"];
    _update_obs_fre = k["update_obs_fre"];
    _grid_points = reset_grid();
    _num = 0;

}

std::vector<std::vector<i64>> create_grid_2d::reset_grid()
{
    f64 x_min = _size[0];
    f64 x_max = _size[1];
    f64 y_min = _size[2];
    f64 y_max = _size[3];

    u32 x_count = static_cast<u32>((x_max - x_min) / _grid_acc) + 1;
    u32 y_count = static_cast<u32>((y_max - y_min) / _grid_acc) + 1;

    std::vector<std::vector<i64>> grid_points(x_count, std::vector<i64>(y_count, 0));

    return grid_points;
}

template<create_grid_2d::GridMode mode>
std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr> create_grid_2d::grid_trans_clouds_show(std::vector<std::vector<i64>> grid_points)
{
    std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr> clouds;

    std::vector<std::pair<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr>> temp_result;

    pcl::PointCloud<pcl::PointXYZ>::Ptr cloud = boost::make_shared<pcl::PointCloud<pcl::PointXYZ>>();
    pcl::PointXYZ pt;

    u32 index = 0;
    bool show = false;
    i64 value;

    #pragma omp parallel
    {
        std::vector<std::pair<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr>> local_result;

        #pragma omp for nowait
        for (u32 i = 0; i < grid_points.size(); ++i)
        {
            for (u32 j = 0; j < grid_points[i].size(); ++j)
            {
                value = grid_points[i][j];

                if constexpr (mode == GridMode::ALL) show = true;
                else if constexpr (mode == GridMode::ZERO) show = (value == 0);
                else if constexpr (mode == GridMode::ONE) show = (value == 1);

                if (show)
                {
                    pt.x = std::round((_size[0] + i * _grid_acc) * 100) / 100.0;
                    pt.y = std::round((_size[2] + j * _grid_acc) * 100) / 100.0;
                    pt.z = 0.0f;

                    pcl::PointCloud<pcl::PointXYZ>::Ptr new_cloud = boost::make_shared<pcl::PointCloud<pcl::PointXYZ>>();
                    new_cloud->points.push_back(pt);

                    local_result.emplace_back(index++, new_cloud);
                }
            }
        }

        #pragma omp critical
        {
            temp_result.insert(temp_result.end(), local_result.begin(), local_result.end());
        }
    }

    for (auto& kv : temp_result) clouds[kv.first] = kv.second;

    return clouds;
}



bool create_grid_2d::cycles(u32 n) 
{
    if (_num++ >= n) 
    {
        _num = 0;
        return 1;
    } else return 0;
}

void create_grid_2d::add_obs(pcl::PointCloud<pcl::PointXYZ>::Ptr xyz)
{
    
    for (const auto& pt : xyz->points)
    {
        u32 i = static_cast<u32>((pt.x - _size[0]) / _grid_acc);
        u32 j = static_cast<u32>((pt.y - _size[2]) / _grid_acc);

        if (i < _grid_points.size() && j < _grid_points[0].size()) _grid_points[i][j] = 1;
    }
}

void create_grid_2d::clear()
{
    if (cycles(_update_obs_fre)) _grid_points = reset_grid();
}

std::pair<std::vector<std::vector<i64>>, std::pair<u32, u32>> create_grid_2d::get_grid_a_start()
{
    u32 origin_x = static_cast<u32>((0 - _size[0]) / _grid_acc);
    u32 origin_y = static_cast<u32>((0 - _size[2]) / _grid_acc);

    std::pair<u32, u32> origin_grid = {origin_x, origin_y}; 

    return { _grid_points, origin_grid };
}

void create_grid_2d::save_grid_as_csv(const std::string& filename)
{
    std::ofstream out_file(filename);

    if (!out_file.is_open()) 
    {
        std::cerr << "无法打开文件 " << filename << " 写入。" << std::endl;
        return;
    }

    for (const auto& row : _grid_points)
    {
        for (size_t i = 0; i < row.size(); ++i)
        {
            out_file << row[i];
            if (i < row.size() - 1) out_file << ","; 
        }
        out_file << std::endl; 
    }

    out_file.close();
    std::cout << "网格数据已保存为 CSV 文件 " << filename << std::endl;
}

/*.............create_grid_2d..................................................................*/
