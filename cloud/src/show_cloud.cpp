#include <ros/ros.h>
#include <sensor_msgs/PointCloud2.h>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>
#include <pcl_ros/point_cloud.h>
#include <pcl/visualization/pcl_visualizer.h>
#include <cstdlib>
#include <pcl/conversions.h>
#include <thread>
#include <vector>
#include <atomic>
#include <mutex>


#include "base/sys/ros/ros.hpp"
#include "base/sys/define/define.hpp"
#include "base/ptc/list/list.hpp"
#include "base/ptc/server/server.hpp"
#include "base/ptc/topic/topic.hpp"

#include "cloud/cloud_show/cloud_show.hpp"
#include "cloud/cloud_filter/cloud_filter.hpp"
#include "cloud/cloud_cl/cloud_cl.hpp"

#include "base_msgs/cloud_data.h"

// CLOUD_SHOW cloud_show("cloud_viewer");
// cloud_type cloud_map;
// CLOUD_CL cloud_cl;

// std::mutex data_mutex;


// void cloud_show_thread()
// {
//     while (ros::ok())
//     {
//         {
//             std::lock_guard<std::mutex> lock(data_mutex);
//             for (auto& [id, cloud] : cloud_map)
//             {
//                 auto fil_data = cloud_cl.Fil_Run(cloud);
//                 cloud_show.Show(fil_data, std::to_string(id));
//             }
//         }
//         cloud_show.SpinOnce(30);
//         std::this_thread::sleep_for(std::chrono::milliseconds(30));
//     }

// }

int main(int argc, char** argv)
{
    MYROS myros(argc, argv, "test1_cloud");

    // MYTOPIC<base_msgs::cloud_data> topic_cloud_data("cloud_data", 100);

    // myros.Wait_Param("yaml_end");
    // MYLIST list;

    // struct PARAM
    // {
    //     f32 vox_size;

    //     f32 limit_x_min, limit_x_max, limit_y_min, limit_y_max, limit_z_min, limit_z_max;

    //     PARAM(MYLIST &list)
    //     {
    //         vox_size = list.Get<i32>("yaml_voxel", 0.1);
    //         limit_x_min = list.Get<f32>("yaml_limit_x_min", -2);
    //         limit_x_max = list.Get<f32>("yaml_limit_x_max", 2);
    //         limit_y_min = list.Get<f32>("yaml_limit_y_min", -2);
    //         limit_y_max = list.Get<f32>("yaml_limit_y_max", 2);
    //         limit_z_min = list.Get<f32>("yaml_limit_z_min", -2);
    //         limit_z_max = list.Get<f32>("yaml_limit_z_max", 2);
    //     }

    // } all_param(list);


    // CLOUD_SHOW::CONFIG config;

    // std::vector<pointcloudfilter*> filters = 
    // {
    //     to_VoxelGrid(all_param.vox_size, all_param.vox_size, all_param.vox_size),
    //     to_PassThrough(all_param.limit_x_min, all_param.limit_x_max, all_param.limit_y_min, 
    //                 all_param.limit_y_max, all_param.limit_z_min, all_param.limit_z_max)
    // };

    // cloud_cl.Fil_Reg(filters);

    // config.height = 1;

    // std::thread viewer_thread(cloud_show_thread);

    // topic_cloud_data.Get([&](const base_msgs::cloud_data::ConstPtr& msg)
    // {
    //     config.x = msg->x;
    //     config.y = msg->y;
    //     config.z = msg->z;

    //     {
    //         std::lock_guard<std::mutex> lock(data_mutex);
    //         cloud_map[msg->id] = cloud_show.Create_Data(cloud_map, msg->id, config);
    //         cloud_show.Clear_All(msg->id, cloud_map, 1);
    //     }
    // });

    


    // while (ros::ok())
    // {
    //     ros::spinOnce();
    //     myros.Delay(100);
    // }

    // viewer_thread.join();

    // return 0;
}
