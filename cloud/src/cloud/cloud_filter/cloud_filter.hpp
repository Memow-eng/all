#pragma once

#include <pcl/filters/voxel_grid.h> 
#include <pcl/filters/passthrough.h>
#include <pcl/filters/statistical_outlier_removal.h>

#include <pcl/point_types.h>
#include <Eigen/Dense>

#include <vector>
#include <cmath>
#include <future>


#include <ros/ros.h>
#include "base/sys/ros/ros.hpp"
#include "base/sys/define/define.hpp"
#include "base/ptc/list/list.hpp"
#include "base/ptc/server/server.hpp"



class pointcloudfilter
{
    public:
        virtual pcl::PointCloud<pcl::PointXYZ>::Ptr Filter(pcl::PointCloud<pcl::PointXYZ>::Ptr cloud) = 0;
        virtual ~pointcloudfilter() {}
};

class VOXELGRID_FILTER : public pointcloudfilter
{
    private:
        f32 leaf_size_x_, leaf_size_y_, leaf_size_z_;
        pcl::VoxelGrid<pcl::PointXYZ> voxel_filter;

    public:
        VOXELGRID_FILTER(f32 leaf_size_x, f32 leaf_size_y, f32 leaf_size_z)
            : leaf_size_x_(leaf_size_x), leaf_size_y_(leaf_size_y), leaf_size_z_(leaf_size_z) 
        {
            voxel_filter.setLeafSize(leaf_size_x_, leaf_size_y_, leaf_size_z_);
        }

        pcl::PointCloud<pcl::PointXYZ>::Ptr Filter(pcl::PointCloud<pcl::PointXYZ>::Ptr cloud) override
        {
            voxel_filter.setInputCloud(cloud);
            pcl::PointCloud<pcl::PointXYZ>::Ptr filtered_cloud(new pcl::PointCloud<pcl::PointXYZ>());
            voxel_filter.filter(*filtered_cloud);
            return filtered_cloud;
        }
};

class PASSTHROUGH_FILTER : public pointcloudfilter
{
    private:
        f32 min_x_, max_x_, min_y_, max_y_, min_z_, max_z_;
        pcl::PassThrough<pcl::PointXYZ> pass_x;
        pcl::PassThrough<pcl::PointXYZ> pass_y;
        pcl::PassThrough<pcl::PointXYZ> pass_z;

    public:
        PASSTHROUGH_FILTER(f32 min_x, f32 max_x, f32 min_y, f32 max_y, f32 min_z, f32 max_z)
            : min_x_(min_x), max_x_(max_x), min_y_(min_y), max_y_(max_y), min_z_(min_z), max_z_(max_z) 
        {
            pass_x.setFilterFieldName("x");
            pass_x.setFilterLimits(min_x_, max_x_);
            pass_y.setFilterFieldName("y");
            pass_y.setFilterLimits(min_y_, max_y_);
            pass_z.setFilterFieldName("z");
            pass_z.setFilterLimits(min_z_, max_z_);
        }

        pcl::PointCloud<pcl::PointXYZ>::Ptr Filter(pcl::PointCloud<pcl::PointXYZ>::Ptr cloud) override
        {
            pass_x.setInputCloud(cloud);
            pass_x.filter(*cloud);
            pass_y.setInputCloud(cloud);
            pass_y.filter(*cloud);
            pass_z.setInputCloud(cloud);
            pass_z.filter(*cloud);

            return cloud;
        }
};



class CLOUD_COLLISION_FILTER : public pointcloudfilter
{
    private:
        f32 wheel_, step_;
        bool is_out_all_;

    public:
        CLOUD_COLLISION_FILTER(f32 wheel = 0.3f, f32 step = 0.1f, bool is_out_all = false)
            : wheel_(wheel), step_(step), is_out_all_(is_out_all) {}


        pcl::PointCloud<pcl::PointXYZ>::Ptr Filter(pcl::PointCloud<pcl::PointXYZ>::Ptr cloud) override
        {
            pcl::PointCloud<pcl::PointXYZ>::Ptr cloud_new(new pcl::PointCloud<pcl::PointXYZ>);

            Eigen::Vector3f right(1.0f, 0.0f, 0.0f);
            Eigen::Vector3f up(0.0f, 1.0f, 0.0f);
            std::vector<Eigen::Vector3f> offsets = 
            {
                wheel_ * (right + up),
                wheel_ * (-right + up),
                wheel_ * (-right - up),
                wheel_ * (right - up)
            };

            const auto& pt = cloud->points[0];
            Eigen::Vector3f center(pt.x, pt.y, pt.z);
            std::vector<Eigen::Vector3f> vertices;


            for (const auto& offset : offsets)  vertices.push_back(center + offset);

            for (u32 i = 0; i < 4; ++i)
            {
                Eigen::Vector3f start = vertices[i];
                Eigen::Vector3f end = vertices[(i + 1) % 4];
                Eigen::Vector3f delta = end - start;
                f32 len = delta.norm();
                if (len < 1e-6f) continue;

                u32 steps = static_cast<u32>(len / step_) + 1;
                Eigen::Vector3f dir = delta / len;

                for (u32 j = 0; j <= steps; ++j)
                {
                    Eigen::Vector3f p = start + dir * (j * step_);
                    cloud_new->points.emplace_back(p.x(), p.y(), p.z());
                }
            }


            if (is_out_all_)
            {
                pcl::PointCloud<pcl::PointXYZ>::Ptr result(new pcl::PointCloud<pcl::PointXYZ>(*cloud));
                result->points.insert(result->points.end(), cloud_new->points.begin(), cloud_new->points.end());
                return result;
            }

            return cloud_new;
        }
};




pointcloudfilter* to_CloudCollision(f32 wheel = 0.3f, f32 step = 0.1f, bool is_out_all = false)
{
    return new CLOUD_COLLISION_FILTER(wheel, step, is_out_all);
}

pointcloudfilter* to_VoxelGrid(f32 leaf_size_x, f32 leaf_size_y, f32 leaf_size_z)
{
    return new VOXELGRID_FILTER(leaf_size_x, leaf_size_y, leaf_size_z);
}

pointcloudfilter* to_PassThrough(f32 min_x, f32 max_x, f32 min_y, f32 max_y, f32 min_z, f32 max_z)
{
    return new PASSTHROUGH_FILTER(min_x, max_x, min_y, max_y, min_z, max_z);
}



