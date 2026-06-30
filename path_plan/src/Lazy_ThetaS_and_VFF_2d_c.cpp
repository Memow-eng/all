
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
#include <stdexcept>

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
#include "base/app/tick/tick.hpp"

#include "pos_control/pos/pos.hpp"


#include "cloud/cloud_show/cloud_show.hpp"
#include "cloud/cloud_filter/cloud_filter.hpp"
#include "cloud/cloud_cl/cloud_cl.hpp"

#include "path_plan/create_plan/create.hpp"
#include "path_plan/plan/Lazy_ThetaS.hpp"
#include "path_plan/grid/grid.hpp"
#include "path_plan/avoid/avoid.hpp"

/***********msg*************************/
#include "std_msgs/String.h"





// 
CLOUD_CL cloud_cl;

/*................配置..................................................................*/
static constexpr u32 cl_max_size = 3000; // 缓冲区大小/点云
static constexpr u32 cl_size = 100;     // 点云每次读取数量

// 路径规划方法
auto me = use_LazyThetaSAndVFF2D(0.5, 1.5); // 排斥力系数  生效距离

std::unordered_map<std::string, f64> config_set = 
{
    { "grid_acc", 0.1}, // 网格精度
    { "obs_only_add", 0}, // 0: 实时刷新 1: 仅添加
    { "update_obs_fre", 20}, // 刷新前保存几次数据

};

std::vector<pointcloudfilter*> filters = 
{
    to_CloudCollision(0.3, 0.1, 0), // 膨胀范围  步长 是否返回全部值
};
/*................配置..................................................................*/









int main(int argc, char **argv)
{
    MYROS myros(argc, argv, "plan_test1");

    MYLIST list;

    avoid_set_pos avoid_set;

    myros.Wait_Param("yaml_cloud_buffer_size");

    //  初始参数读取, 后续添加等待参数
    struct PARAM
    {
        f32 limit_x_min, limit_x_max, limit_y_min, limit_y_max, limit_z_min, limit_z_max;

        u32 size;

        PARAM(MYLIST &list)
        {
            limit_x_min = list.Get<f32>("yaml_limit_x_min", -2);
            limit_x_max = list.Get<f32>("yaml_limit_x_max", 2);
            limit_y_min = list.Get<f32>("yaml_limit_y_min", -2);
            limit_y_max = list.Get<f32>("yaml_limit_y_max", 2);
            limit_z_min = list.Get<f32>("yaml_limit_z_min", -2);
            limit_z_max = list.Get<f32>("yaml_limit_z_max", 2);
        }

    } all_param(list);


    cloud_cl.Fil_Reg(filters);

    static constexpr u32 cl_b_size = 24 * cl_size;
    SHARE_MEM<POS_TYPE::XYZ_CLOUD, 8 + 24 * cl_max_size> clouds_data("clouds");

    POS_TYPE::XYZ_CLOUD cl_data[cl_size];



    std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr> cloud_grid_show;
    std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZRGB>::Ptr> cloud_grid_show_rgb;


    std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr> cloud_path_show;
    std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZRGB>::Ptr> cloud_path_show_rgb;


    std::pair<pcl::PointCloud<pcl::PointXYZ>::Ptr, std::vector<std::vector<i64>>> out_data;

    std::unordered_map<std::string, f64> config = 
    {
        { "x_min", all_param.limit_x_min},
        { "x_max", all_param.limit_x_max},
        { "y_min", all_param.limit_y_min},
        { "y_max", all_param.limit_y_max},
    };
    config.merge(config_set);

    path_use planner(me, config);

    CLOUD_SHOW cloud_show("cloud_viewer", 0.5, config);

    // 显示
    auto show_clouds_thread = [&]()
    {
        static u32 count = 0;
        static auto start = std::chrono::high_resolution_clock::now();

        Tick tick(50); // 20hz

        std::this_thread::sleep_for(std::chrono::milliseconds(500)); // 必须加,等待数据生成

        

        while (ros::ok())
        {

            cloud_grid_show = planner.grid_trans_clouds_show<create_grid_2d::GridMode::ONE>(out_data.second);
            cloud_grid_show_rgb = cloud_show.add_RGB(cloud_grid_show, 255, 255, 255);

            for (auto& [id, cloud] : cloud_grid_show_rgb) cloud_show.Show(cloud, std::to_string(id));

            cloud_path_show[0] = out_data.first;

            cloud_path_show_rgb = cloud_show.add_RGB(cloud_path_show, 0, 255, 0);
            for (auto& [id, cloud] : cloud_path_show_rgb) cloud_show.Show(cloud, std::to_string(id));
            cloud_show.SpinOnce(1, true);
 
            // // 计算速度
            // count++;
            // auto end = std::chrono::high_resolution_clock::now();
            // std::chrono::duration<double> duration = end - start;
            // std::cout << "show_clouds_thread  " <<  duration.count() << " 秒" << std::endl;
            // start = end;

            tick.Wait();
        }
    };

    auto get_clouds_thread = [&]()
    {
        static u32 count = 0;
        static auto start = std::chrono::high_resolution_clock::now();

        std::unordered_map<u32, pcl::PointCloud<pcl::PointXYZ>::Ptr> cloud_map;

        Tick tick(5); // 200hz 最高1700hz左右

        while (ros::ok())
        {
            clouds_data.ReadBuffer(cl_data, cl_b_size);
            if (!cloud_show.Create_Data(cl_data, cl_size, cloud_map)) continue;

            for (auto& [id, cloud] : cloud_map)
            {
                pcl::PointCloud<pcl::PointXYZ>::Ptr fil_data = cloud_cl.Fil_Run(cloud);

                planner.update_grid(fil_data);
            }

            out_data = planner.run();
            
            planner.clear();

            tick.Wait();
        }
    };



    auto thread_with_restart = [](auto func, const std::string& name) 
    {
        return std::thread([=]() 
        {
            while (ros::ok()) 
            {
                try {func(); break; } 
                catch (const std::exception& e) {std::cerr << "[异常] " << name << ": " << e.what() << std::endl;} 
                catch (...) {std::cerr << "[未知异常] " << name << " 捕获未知错误" << std::endl;}
                std::cerr << "[重启] 线程 " << name << " 将自动重启" << std::endl;
                std::this_thread::sleep_for(std::chrono::milliseconds(500)); 
            }
            std::cerr << "[终止] 线程 " << name << " 彻底退出" << std::endl;
        });
    };





    // std::thread show_thread(show_clouds_thread);
    std::thread get_thread = thread_with_restart(get_clouds_thread, "get_clouds_thread");

    while (ros::ok())
    {
        try {show_clouds_thread(); break;} 
        catch (const std::exception& e) {std::cerr << "[异常] show_clouds_thread: " << e.what() << std::endl;} 
        catch (...) {std::cerr << "[未知异常] show_clouds_thread 捕获未知错误" << std::endl;}
        std::cerr << "[重启] show_clouds_thread 将重启" << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    get_thread.join();


    return 0;
}






 