#pragma once


#include <ros/ros.h>
#include "base/sys/ros/ros.hpp"
#include "base/sys/define/define.hpp"
#include "base/ptc/list/list.hpp"
#include "base/ptc/server/server.hpp"
#include <vector>
#include <omp.h>


#include <ros/ros.h>
#include <sensor_msgs/PointCloud2.h>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>
#include <pcl_ros/point_cloud.h>
#include <pcl/visualization/pcl_visualizer.h>
#include <cstdlib>
#include <pcl/conversions.h>
#include <atomic>
#include "base/app/pos/pos_type.hpp"
#include <unordered_map>


using cloud_type = std::map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr>;

class CLOUD_SHOW
{
    public:
        struct CONFIG
        {
            u32 height;
            f64 x;
            f64 y;
            f64 z;
        };

    public:
        CLOUD_SHOW(std::string viewer_name = "cloud_viewer", f32 size = 0.5, const std::unordered_map<std::string, f64>& config = {});
       
        void SpinOnce(u32 ms = 100, bool spin = true);   
        void Show(pcl::PointCloud<pcl::PointXYZRGB>::Ptr cloud, std::string cloud_name, f32 size = 5, u8 save = 0, size_t max_frames = 2000);

        void Clear_All(i32 id, cloud_type &clouds, i32 n);
        bool Create_Data(POS_TYPE::XYZ_CLOUD* cl_data, u32 cl_size, std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr>& cloud_map);
        void Set_Window_Size(u32 width = 800, u32 height = 600);

        std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZRGB>::Ptr> add_RGB
        (const std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr>& input_cloud, u8 r, u8 g, u8 b);

    private:
        pcl::visualization::PCLVisualizer viewer_;
        void Add_CoordinateSystem(f32 size = 0.5);    
        void Set_Background_Color(f32 r = 0, f32 g = 0, f32 b = 0);
        void Remove(std::string cloud_name);
        void RemoveAll();
        void Close(); 

    private:
        u32 window_width_; 
        u32 window_height_;  
};

CLOUD_SHOW::CLOUD_SHOW(std::string viewer_name, f32 size,
                       const std::unordered_map<std::string, f64>& config)
    : viewer_(viewer_name)
{
    Add_CoordinateSystem(size);
    Set_Background_Color();
    Set_Window_Size();

    // 默认值
    f64 x_min = -10, x_max = 10;
    f64 y_min = -10, y_max = 10;

    if (config.count("x_min")) x_min = config.at("x_min");
    if (config.count("x_max")) x_max = config.at("x_max");
    if (config.count("y_min")) y_min = config.at("y_min");
    if (config.count("y_max")) y_max = config.at("y_max");

    // 中心点
    f64 center_x = (x_min + x_max) / 2.0;
    f64 center_y = (y_min + y_max) / 2.0;
    f64 center_z = 0.0;

    // 对角线长度用于视距缩放
    f64 diag = std::max(x_max - x_min, y_max - y_min);
    f64 height = diag * 2.5;  // 视野高度

    // 设置为从上往下看（Z轴向下）
    viewer_.setCameraPosition(
        center_x, center_y, center_z + height,   // 相机位置 (x, y, z)
        center_x, center_y, center_z,            // 目标点
        1.0, 0.0, 0.0                             // 相机向上方向（X轴朝上）
    );
}



void CLOUD_SHOW::Set_Background_Color(f32 r, f32 g, f32 b)
{
    viewer_.setBackgroundColor(r, g, b);
}

void CLOUD_SHOW::Set_Window_Size(u32 width, u32 height)
{
    window_width_ = width;
    window_height_ = height;
    viewer_.setSize(window_width_, window_height_);
}

void CLOUD_SHOW::Add_CoordinateSystem(f32 size)
{
    viewer_.addCoordinateSystem(size);
}

void CLOUD_SHOW::SpinOnce(u32 ms, bool spin)
{
    viewer_.spinOnce(ms, spin);
}

void CLOUD_SHOW::Close()
{
    viewer_.close();
}

void CLOUD_SHOW::Show(pcl::PointCloud<pcl::PointXYZRGB>::Ptr cloud, std::string cloud_name, f32 size, u8 save, size_t max_frames)
{
    if (!viewer_.updatePointCloud(cloud, cloud_name))
    {
        pcl::visualization::PointCloudColorHandlerRGBField<pcl::PointXYZRGB> color_handler(cloud);
        viewer_.addPointCloud<pcl::PointXYZRGB>(cloud, color_handler, cloud_name);
        viewer_.setPointCloudRenderingProperties(pcl::visualization::PCL_VISUALIZER_POINT_SIZE, size, cloud_name);
        if (!save) return;

        static std::deque<std::vector<std::string>> recent_frames;

        std::vector<std::string> current_frame;

        for (const auto& pt : cloud->points)
        {
            std::ostringstream oss;
            oss << pt.x << " " << pt.y << " " << pt.z << " "
                << static_cast<int>(pt.r) << " "
                << static_cast<int>(pt.g) << " "
                << static_cast<int>(pt.b);
            current_frame.push_back(oss.str());
        }

        recent_frames.push_back(std::move(current_frame));

        while (recent_frames.size() > max_frames) recent_frames.pop_front();

        std::string save_path = "/home/cwkj/catkin_ws/src/all/path_plan/temp/temp.txt";
        std::ofstream ofs(save_path, std::ios::out | std::ios::trunc);
        if (!ofs.is_open()) return;

        for (const auto& frame : recent_frames) for (const auto& line : frame) ofs << line << "\n";

        ofs.close();
    }

}





void CLOUD_SHOW::Remove(std::string cloud_name)
{
    viewer_.removePointCloud(cloud_name);
}

void CLOUD_SHOW::RemoveAll()
{
    viewer_.removeAllPointClouds();
}

void CLOUD_SHOW::Clear_All(i32 id, cloud_type &clouds, i32 n)
{
    static i32 last_id = -1; 
    static i32 decrease_count = 0; 

    if (id < last_id) decrease_count++; 

    if (decrease_count >= n) 
    {
        RemoveAll();    
        clouds.clear();    
        decrease_count = 0; 
    }

    last_id = id; 
}



bool CLOUD_SHOW::Create_Data(POS_TYPE::XYZ_CLOUD* cl_data, u32 cl_size, std::unordered_map<u32, boost::shared_ptr<pcl::PointCloud<pcl::PointXYZ>>>& cloud_map)
{
    std::vector<std::pair<u32, boost::shared_ptr<pcl::PointCloud<pcl::PointXYZ>>>> temp_data;

    #pragma omp parallel
    {
        std::vector<std::pair<u32, boost::shared_ptr<pcl::PointCloud<pcl::PointXYZ>>>> local_data;

        #pragma omp for nowait
        for (int i = 0; i < static_cast<int>(cl_size); ++i)
        {
            POS_TYPE::XYZ_CLOUD& pt = cl_data[i];

            if (std::abs(pt.x) < 0.01 || std::abs(pt.y) < 0.01) continue;
            
            boost::shared_ptr<pcl::PointCloud<pcl::PointXYZ>> cloud = boost::make_shared<pcl::PointCloud<pcl::PointXYZ>>();
            cloud->points.reserve(1);
            cloud->points.emplace_back(pt.x, pt.y, pt.z);
            cloud->width = 1;
            cloud->height = 1;
            cloud->is_dense = true;

            local_data.emplace_back(i, boost::move(cloud));
        }

        #pragma omp critical
        temp_data.insert(temp_data.end(), local_data.begin(), local_data.end());
    }

    cloud_map.clear();
    cloud_map.reserve(temp_data.size());

    for (auto& kv : temp_data)
        cloud_map.emplace(kv.first, boost::move(kv.second));

    return true;
}






std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZRGB>::Ptr> 
CLOUD_SHOW::add_RGB(const std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr>& input_cloud, u8 r, u8 g, u8 b)
{
    std::vector<std::pair<u32, pcl::PointCloud<pcl::PointXYZRGB>::Ptr>> temp_result;

    std::vector<std::pair<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr>> cloud_vec(input_cloud.begin(), input_cloud.end());

    #pragma omp parallel
    {
        std::vector<std::pair<u32, pcl::PointCloud<pcl::PointXYZRGB>::Ptr>> local_result;

        #pragma omp for nowait
        for (int i = 0; i < cloud_vec.size(); ++i)
        {
            u32 key = cloud_vec[i].first;
            auto cloud_ptr = cloud_vec[i].second;

            pcl::PointCloud<pcl::PointXYZRGB>::Ptr new_cloud(new pcl::PointCloud<pcl::PointXYZRGB>());
            new_cloud->header   = cloud_ptr->header;
            new_cloud->width    = cloud_ptr->width;
            new_cloud->height   = cloud_ptr->height;
            new_cloud->is_dense = cloud_ptr->is_dense;

            new_cloud->points.reserve(cloud_ptr->points.size());

            for (const auto& pt : cloud_ptr->points)
            {
                pcl::PointXYZRGB pt_rgb;
                pt_rgb.x = pt.x;
                pt_rgb.y = pt.y;
                pt_rgb.z = pt.z;
                pt_rgb.r = r;
                pt_rgb.g = g;
                pt_rgb.b = b;
                new_cloud->points.push_back(pt_rgb);
            }

            local_result.emplace_back(key, new_cloud);
        }

        #pragma omp critical
        {
            temp_result.insert(temp_result.end(), local_result.begin(), local_result.end());
        }
    }

    std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZRGB>::Ptr> output_cloud_map;
    for (auto& kv : temp_result)
    {
        output_cloud_map[kv.first] = kv.second;
    }

    return output_cloud_map;
}







