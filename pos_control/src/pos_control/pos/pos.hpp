#pragma once



#include "ros/ros.h"
#include "base/sys/define/define.hpp"
#include "base/app/pos/pos_type.hpp"
#include "base/app/share_mem/share_mem.hpp"
#include "base/app/work/work.hpp"
#include <deque>
#include <unordered_map>
#include <Eigen/Geometry>
#include <sstream>
#include <regex>

#define NC 0.000666333444555


inline const std::function<bool()>  default_mid_fun  = [](){ return false; };
inline const std::function<void()> default_end_fun  = [](){ u8 num; };
inline const std::function<bool()> default_condition  = [](){ return 1; };


static f64 start_zone = 0.2;
static f64 start_zone_yaw = 5;




class POS
{
    private:
        SHARE_MEM<POS_TYPE::XYZ> now_pos;
        SHARE_MEM<POS_TYPE::XYZ> set_pos_data_mem;
        SHARE_MEM<u8> land_mem;
        SHARE_MEM<u8> land_state_mem;

        SHARE_MEM<POS_TYPE::XYZ> aim_pos_mem;

        POS_TYPE::XYZ _set_pos_data;
        std::deque<f64> pos_x, pos_y, pos_z, pos_yaw;
        POS_TYPE::XYZ new_pos_data;

        std::unordered_map<std::string, std::deque<POS_TYPE::XYZ>> path_map;

        std::unordered_map<std::string, bool> path_flags;

        u8 CheckPosition_(f64 x, f64 y, f64 z, f64 yaw, f64 zonexy, f64 zonez, f64 zoneyaw = 5);

        inline f64 NormalizeYaw(f64 yaw);

        void Send();

        struct 
        {
          f64 dz;  
        }speed;

        struct PATHEVENT 
        {
            std::deque<POS_TYPE::XYZ> path;  
            std::deque<POS_TYPE::XYZ> remain_path;
            std::function<bool()> condition;
            bool completed;
        };

        std::unordered_map<std::string, PATHEVENT> path_events;

        std::unordered_map<std::string, u32> path_counters;  

        f64 zonexy_, zonez_, zoneyaw_;


    public:
        enum class CamFacing 
        {
            XP_XwithYN_YwithZP_ZwithNONE, ZN_XwithYN_YwithXN_ZwithNONE,
            ZN_XwithXN_YwithYP_ZwithNONE, ZN_XwithYP_YwithXP_ZwithNONE,
            ZN_XwithXP_YwithYN_ZwithNONE
        };

    public:
        POS();
        void Stop(u8 kepp_z = 0);

        void Set_XYZ(f64 x, f64 y, f64 z);
        void Set_XY(f64 x, f64 y);
        void Set_Z(f64 z);
        void Set_YAW(f64 yaw);

        u16 Check_Z(f64 zz, f64 zone = start_zone);
        u16 Check_XY(f64 x, f64 y, f64 zone = start_zone);
        u16 Check_XYZ(f64 x, f64 y, f64 z, f64 zone = start_zone);
        u16 Check_YAW(f64 yaw, f64 zone = 5);

        void Set_Zone(f64 zonexy = NC, f64 zonez = NC, f64 zoneyaw = NC);

        void Take_Off(f64 h, f64 speed_lim = 0.5, f64 zone = start_zone);
        u8 Land(f64 speed_lim = 1, f64 zone = start_zone);

        void Reset_Path(const std::string& name);

        void Create_Path(const std::string& name, const std::deque<POS_TYPE::XYZ>& path, const std::function<bool()>& condition = default_condition);

        void Run_Path(const std::string& name, 
        const std::function<bool()>& mid_fun = default_mid_fun,
        const std::function<void()>& end_fun = default_end_fun, f64 zone = start_zone);

        void Get_Pos(POS_TYPE::XYZ& pos);
        void Get_Set_Pos(POS_TYPE::XYZ& pos);
        bool Get_Next_Set_Pos(POS_TYPE::XYZ& pos);

        void Get_AimPos(POS_TYPE::XYZ& pos);

        void Update_Path(const std::string& name, const std::deque<POS_TYPE::XYZ>& new_path, const std::function<bool()>& condition = default_condition);
        void Path_Continue(const std::string& name, const std::function<bool()>& condition = default_condition);


        void Select_Clear(const std::string& name);

        Eigen::Quaterniond get_q_cam_to_body(POS::CamFacing face);

        std::pair<POS_TYPE::XYZ, POS_TYPE::XYZ>  part_trans_local(f64 px, f64 py,
                                            f64 len, f64 scale,
                                            f64 dis_x, f64 dis_y,
                                            const Eigen::Vector3d& cam_to_uav_body,
                                            POS::CamFacing cam_facing);

        u8 Select_Path_Get_NUM();


        u8 Select_Path(const std::string& path_name, const std::vector<POS_TYPE::XYZ>& coords);
        u8 Select_Path(const std::string& path_name, const std::vector<std::vector<POS_TYPE::XYZ>>& grouped_coords);
        u8 Select_Path(const std::string& path_name, const std::vector<u32>& trigger_counts);
};

POS::POS():
        now_pos("now_pos"), set_pos_data_mem("set_pos"), land_mem("land"), land_state_mem("land_state"),
        aim_pos_mem("aim_pos")
{
    _set_pos_data = *set_pos_data_mem.Get();
    zonexy_ = start_zone, zonez_ = start_zone, zoneyaw_ = start_zone_yaw;
}

inline void POS::Send()
{
    set_pos_data_mem.Set(_set_pos_data);
}

void POS::Set_XYZ(f64 x, f64 y, f64 z)
{
    if (x != NC) _set_pos_data.x = x;
    if (y != NC) _set_pos_data.y = y;
    if (z != NC) _set_pos_data.z = z;
    Send();
}

void POS::Set_XY(f64 x, f64 y)
{
    if (x != NC) _set_pos_data.x = x;
    if (y != NC) _set_pos_data.y = y;
    Send();
}

void POS::Set_Z(f64 z)
{
    if (z != NC) _set_pos_data.z = z;
    Send();
}


void POS::Set_YAW(f64 yaw)
{
    if (yaw != NC) _set_pos_data.yaw = yaw;
    Send();
}

inline f64 POS::NormalizeYaw(f64 yaw)
{
    while (yaw >  360) yaw -= 2 * 360;
    while (yaw < -360) yaw += 2 * 360;
    return yaw;
}


u8 POS::CheckPosition_(f64 x, f64 y, f64 z, f64 yaw, f64 zonexy, f64 zonez, f64 zoneyaw)
{
    Set_XYZ(x, y, z); // 设置目标位置，内部可能设 _set_pos_data
    Set_YAW(yaw);

    new_pos_data = *now_pos.Get(); 

    pos_x.push_back(new_pos_data.x);
    pos_y.push_back(new_pos_data.y);
    pos_z.push_back(new_pos_data.z);
    pos_yaw.push_back(new_pos_data.yaw); 



    if (pos_x.size() > 10) pos_x.pop_front();
    if (pos_y.size() > 10) pos_y.pop_front();
    if (pos_z.size() > 5) pos_z.pop_front();
    if (pos_yaw.size() > 10) pos_yaw.pop_front();

    f64 sum_x = 0, sum_y = 0, sum_z = 0, sum_yaw = 0;

    for (f64 val : pos_x)   sum_x   += val - _set_pos_data.x;
    for (f64 val : pos_y)   sum_y   += val - _set_pos_data.y;
    for (f64 val : pos_z)   sum_z   += val - _set_pos_data.z;
    for (f64 val : pos_yaw) sum_yaw += NormalizeYaw(val - _set_pos_data.yaw);

    f64 average_x   = sum_x   / pos_x.size();
    f64 average_y   = sum_y   / pos_y.size();
    f64 average_z   = sum_z   / pos_z.size();
    f64 average_yaw = sum_yaw / pos_yaw.size();

    if (zonexy   != NC) zonexy_   = zonexy;
    if (zonez    != NC) zonez_    = zonez;
    if (zoneyaw  != NC) zoneyaw_  = zoneyaw;

    // std::cout << "x: " << new_pos_data.x << " y: " << new_pos_data.y << " z: " << new_pos_data.z << " yaw: " << new_pos_data.yaw << std::endl;
    // std::cout << "x: " << _set_pos_data.x << " y: " << _set_pos_data.y << " z: " << _set_pos_data.z << " yaw: " << _set_pos_data.yaw << std::endl;
    // std::cout << "average_x: " << average_x << " average_y: " << average_y << " average_z: " << average_z << " average_yaw: " << average_yaw << std::endl;
    // std::cout << "zonexy: " << zonexy_ << " zonez: " << zonez_ << " zoneyaw: " << zoneyaw_ << std::endl;

    if (abs(average_x) < zonexy_ && abs(average_y) < zonexy_ && abs(average_z) < zonez_  && abs(average_yaw) < zoneyaw_) return 1;

    return 0;
}



u16 POS::Check_Z(f64 zz, f64 zone)
{
    return CheckPosition_(NC, NC, zz, NC, NC, zone, NC);
}

u16 POS::Check_XY(f64 x, f64 y, f64 zone)
{
    return CheckPosition_(x, y, NC, NC, zone, NC, NC);
}

u16 POS::Check_XYZ(f64 x, f64 y, f64 z, f64 zone)
{
    return CheckPosition_(x, y, z, NC, zone, zone, NC);
}

u16 POS::Check_YAW(f64 yaw, f64 zone)
{
    return CheckPosition_(NC, NC, NC, yaw, NC, NC, zone);
}


void POS::Set_Zone(f64 zonexy, f64 zonez, f64 zoneyaw)
{
    if (zonexy   != NC) zonexy_   = zonexy;
    if (zonez    != NC) zonez_    = zonez;
    if (zoneyaw  != NC) zoneyaw_  = zoneyaw;
}


void POS::Take_Off(f64 h, f64 speed_lim, f64 zone)
{
    while (ros::ok())
    {
        ros::WallDuration(0.1).sleep();
        new_pos_data = *now_pos.Get();
        speed.dz = h - new_pos_data.z;

        speed.dz = std::clamp(speed.dz, -speed_lim, speed_lim);

        Set_Z(new_pos_data.z + speed.dz);

        if (abs(new_pos_data.z + speed.dz - h) < zone) break;
    }
}

u8 POS::Land(f64 speed_lim, f64 zone)
{
    while (ros::ok())
    {
        ros::WallDuration(0.1).sleep();
        new_pos_data = *now_pos.Get();
        speed.dz = -10 - new_pos_data.z;

        speed.dz = std::clamp(speed.dz, -speed_lim, speed_lim);

        Set_Z(new_pos_data.z + speed.dz);

        if (abs(new_pos_data.z) < zone)  land_mem.Set(1);
        if (*land_state_mem.Get()) break;
    }
    return 1;
}

void POS::Update_Path(const std::string& name, const std::deque<POS_TYPE::XYZ>& new_path, const std::function<bool()>& condition)
{
    if (path_events.find(name) != path_events.end()) 
    {
        path_events[name].path = new_path;  
        path_events[name].condition = condition;
        path_events[name].completed = false;
    }
}

void POS::Path_Continue(const std::string& name, const std::function<bool()>& condition)
{
    if (path_events.find(name) != path_events.end()) 
    {
        path_events[name].path = path_events[name].remain_path;  
        path_events[name].condition = condition;
        path_events[name].completed = false;
    }
}


void POS::Create_Path(const std::string& name, const std::deque<POS_TYPE::XYZ>& path, const std::function<bool()>& condition)
{
    path_events[name] = {path, path, condition, false};
}

void POS::Stop(u8 kepp_z)
{
    POS_TYPE::XYZ cur_pos = *now_pos.Get(); 
    if (kepp_z) Set_XYZ(cur_pos.x, cur_pos.y, cur_pos.z);  
    else Set_XYZ(cur_pos.x, cur_pos.y, NC);
}


void POS::Run_Path(const std::string& name, const std::function<bool()>& mid_fun, const std::function<void()>& end_fun, f64 zone)
{
    if (path_events.find(name) == path_events.end()) return;

    PATHEVENT& event = path_events[name];
    if (event.completed) return;

    u8 end_all = 0;
    while(1)
    {
        for (const auto& point : event.path) 
        {
            

            while (!Check_XYZ(point.x, point.y, point.z, zone)) 
            {
                if (mid_fun()) 
                {
                    end_all = 1;
                    break;
                }
                ros::WallDuration(0.1).sleep();
            }
            if (Check_XYZ(point.x, point.y, point.z, zone)) 
            {
                if (!event.remain_path.empty()) event.remain_path.pop_front();
            }
            
            while (!event.condition()) ros::WallDuration(0.1).sleep();

            if (end_all) break;
        }

        event.completed = true; 
        end_fun();

        if (event.completed) break;
    }
}


void POS::Get_Pos(POS_TYPE::XYZ& pos)
{
    pos = *now_pos.Get();
}

void POS::Get_Set_Pos(POS_TYPE::XYZ& pos)
{
    pos = _set_pos_data;
}

bool POS::Get_Next_Set_Pos(POS_TYPE::XYZ& pos)
{
    for (auto& kv : path_events)
    {
        auto& event = kv.second;
        if (!event.completed && !event.remain_path.empty())
        {
            pos = event.remain_path.front();
            return true;
        }
    }
    return false; // 没有找到未完成路径
}


void POS::Get_AimPos(POS_TYPE::XYZ& pos)
{
    pos = *aim_pos_mem.Get();
}

void POS::Reset_Path(const std::string& name)
{
    if (path_events.find(name) != path_events.end())  path_events[name].completed = false;

}


u8 POS::Select_Path(const std::string& path_name, const std::vector<u32>& trigger_counts)
{
    if (path_counters.find(path_name) == path_counters.end())
        path_counters[path_name] = 0;

    path_counters[path_name]++;

    u32 count = path_counters[path_name];
    for (auto val : trigger_counts)
    {
        if (count == val) return 1;
    }

    return 0;
}

u8 POS::Select_Path(const std::string& path_name, const std::vector<POS_TYPE::XYZ>& coords)
{
    for (const auto& target : coords)if (_set_pos_data == target) return 1;

    return 0;
}

u8 POS::Select_Path(const std::string& path_name, const std::vector<std::vector<POS_TYPE::XYZ>>& grouped_coords)
{
    for (u8 group_id = 0; group_id < grouped_coords.size(); ++group_id)
    {
        for (const auto& target : grouped_coords[group_id])    if (_set_pos_data == target)    return group_id + 1;
    }

    return 0;
}




u8 POS::Select_Path_Get_NUM()
{
    if (path_counters.find("Select_Path_Get_NUM") == path_counters.end())
        path_counters["Select_Path_Get_NUM"] = 0;

    path_counters["Select_Path_Get_NUM"]++;

    return path_counters["Select_Path_Get_NUM"] - 1;

}


void POS::Select_Clear(const std::string& path_name)
{
    if (path_counters.find(path_name) != path_counters.end())    path_counters[path_name] = 0;  
}


Eigen::Quaterniond POS::get_q_cam_to_body(POS::CamFacing face) 
{
    using Eigen::Quaterniond;
    using Eigen::AngleAxisd;
    using Eigen::Vector3d;
    using Eigen::Matrix3d;

    // 面朝x正方向, 初始 相机x正朝向y负, 相机y正朝向z正
    if (face == POS::CamFacing::XP_XwithYN_YwithZP_ZwithNONE) 
    {
        Matrix3d mat;
        mat << 0,  0,  1, 
              -1,  0,  0, 
               0, -1,  0; 
        return Quaterniond(mat).normalized();
    }

    // // 面朝z负方向, 初始 相机x正朝向y负, 相机y正朝向x负
    if (face == POS::CamFacing::ZN_XwithYN_YwithXN_ZwithNONE)
    {
        Matrix3d mat;
        mat <<  0, -1,  0, 
               -1,  0,  0, 
                0,  0, -1;  
        return Quaterniond(mat).normalized();
    }
    // // 面朝z负方向, 初始 相机x正朝向x负, 相机y正朝向y正
    if (face == POS::CamFacing::ZN_XwithXN_YwithYP_ZwithNONE)
    {
        Matrix3d mat;
        mat << 1,  0,  0,
                0,  -1,  0,
                0,  0, -1;
        return Quaterniond(mat).normalized();
    }
    // // 面朝z负方向, 初始 相机x正朝向y正, 相机y正朝向x正...
    if (face == POS::CamFacing::ZN_XwithYP_YwithXP_ZwithNONE)
    {
        Matrix3d mat;
        mat <<  0,  -1,  0,
                -1,  0,  0,
                0,  0, -1;
        return Quaterniond(mat).normalized();
    }
    // // 面朝z负方向, 初始 相机x正朝向x正, 相机y正朝向y负
    if (face == POS::CamFacing::ZN_XwithXP_YwithYN_ZwithNONE)
    {
        Matrix3d mat;
        mat <<  -1,  0,  0,
                0, 1,  0,
                0,  0, -1;
        return Quaterniond(mat).normalized();
    }




    return Quaterniond::Identity(); 
}



std::pair<POS_TYPE::XYZ, POS_TYPE::XYZ>  POS::part_trans_local(f64 px, f64 py,
                                    f64 len, f64 scale,
                                    f64 dis_x, f64 dis_y,
                                    const Eigen::Vector3d& cam_to_uav_body,
                                    POS::CamFacing cam_facing)
{
    new_pos_data = *now_pos.Get(); 

    Eigen::Quaterniond q_body_world(new_pos_data.orin_w,
                                    new_pos_data.ori_x,
                                    new_pos_data.ori_y,
                                    new_pos_data.ori_z);

    // std::cout << "orin_w: " << new_pos_data.orin_w 
    //           << " ori_x: " << new_pos_data.ori_x 
    //           << " ori_y: " << new_pos_data.ori_y 
    //           << " ori_z: " << new_pos_data.ori_z << std::endl;

    f64 img_x = (px - dis_x) * len * scale;
    f64 img_y = (py - dis_y) * len * scale;
    // std::cout << "img_x: " << img_x << " img_y: " << img_y << std::endl;

    Eigen::Vector3d cam_point(img_x, img_y, len);

    Eigen::Quaterniond q_cam_to_body = get_q_cam_to_body(cam_facing);
    Eigen::Vector3d point_body = q_cam_to_body * cam_point;

    Eigen::Vector3d point_world = q_body_world * point_body;
    Eigen::Vector3d offset_world = q_body_world * cam_to_uav_body;

    Eigen::Vector3d final_dis = point_world + offset_world;
    Eigen::Vector3d final_world = Eigen::Vector3d(new_pos_data.x, new_pos_data.y, new_pos_data.z) + final_dis;


    POS_TYPE::XYZ pos2 = POS_TYPE::XYZ{final_world.x(), final_world.y(), final_world.z()};
    POS_TYPE::XYZ pos1 = POS_TYPE::XYZ{final_dis.x(), final_dis.y(), final_dis.z()};



    return {pos1, pos2};
}
