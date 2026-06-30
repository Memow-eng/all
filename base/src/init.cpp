#include "ros/ros.h"
#include "std_msgs/String.h"
#include <ros/package.h>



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
/***********msg*************************/
#include "base_msgs/fly_pos.h"

std::unique_ptr<GET_POS<geometry_msgs::PoseStamped, base_msgs::fly_pos, MODE_SEND>> get_pos_send;
std::unique_ptr<GET_POS<geometry_msgs::PoseStamped, base_msgs::fly_pos, MODE_NOSEND>> get_pos_nosend;

int main(int argc, char **argv)
{
    MYROS myros(argc, argv, "init");
    MYLIST list;

    myros.Wait_Param("yaml_end");

    u8 land;

    struct PARAM
    {
        i32 global;
        i32 fre;

        i32 auto_offboard, auto_offboard_mode;

        f64 start_z;

        i32 unlock_p, unlock_mode;

        f64 speed_xy_lim;

        f64 limit_x_min, limit_x_max, limit_y_min, limit_y_max, limit_z_min, limit_z_max;

        PARAM(MYLIST &list)
        {
            global = list.Get<i32>("yaml_pos_global", 0);
            fre = list.Get<i32>("yaml_pos_fre", 30);
            auto_offboard = list.Get<i32>("yaml_offboard/data", 0);
            auto_offboard_mode = list.Get<i32>("yaml_offboard/auto_in/data", 0);

            start_z = list.Get<f64>("yaml_start_z", 0.5);

            unlock_p = list.Get<i32>("yaml_unlock/data", 0);
            unlock_mode = list.Get<i32>("yaml_unlock/auto_in/data", 0);

            speed_xy_lim = list.Get<f32>("yaml_xy_speed", 0.5);

            limit_x_min = list.Get<f32>("yaml_limit_x_min", -2);
            limit_x_max = list.Get<f32>("yaml_limit_x_max", 2);
            limit_y_min = list.Get<f32>("yaml_limit_y_min", -2);
            limit_y_max = list.Get<f32>("yaml_limit_y_max", 2);
            limit_z_min = list.Get<f32>("yaml_limit_z_min", -2);
            limit_z_max = list.Get<f32>("yaml_limit_z_max", 2);
        }

    } all_param(list);

    myros.INFO(std::to_string(all_param.global) + " " + std::to_string(all_param.fre));

    std::function<POS_TYPE::XYZ()> get_pos_data_func;

    if (all_param.global)
    {
        get_pos_send = std::make_unique<GET_POS<geometry_msgs::PoseStamped, base_msgs::fly_pos, MODE_SEND>>(
            "mavros/local_position/pose", 10, "fly_pos", 10);
        get_pos_data_func = [&]() { return get_pos_send->Get_Pos_Data(); };
    }
    else
    {
        get_pos_nosend = std::make_unique<GET_POS<geometry_msgs::PoseStamped, base_msgs::fly_pos, MODE_NOSEND>>(
            "mavros/local_position/pose", 10, "fly_pos", 10);
        get_pos_data_func = [&]() { return get_pos_nosend->Get_Pos_Data(); };
    }

    SET_POS<geometry_msgs::PoseStamped> set_pos("mavros/setpoint_position/local", 10, all_param.fre);

    POS_TYPE::XYZ em = {};
    SHARE_MEM<POS_TYPE::XYZ> now_pos("now_pos");
    SHARE_MEM<POS_TYPE::XYZ> set_pos_data_mem("set_pos");
    SHARE_MEM<POS_TYPE::XYZ> avoid_pos_data_mem("avoid_pos");

    avoid_pos_data_mem.Set(em);
    SHARE_MEM<u8> in_offboard("in_offboard");
    SHARE_MEM<u8> in_unlock("in_unlock");
    SHARE_MEM<u8> land_mem("land");
    SHARE_MEM<u8> land_state_mem("land_state");

    SHARE_MEM<u8> mode_mem("fly_mode");
    SHARE_MEM<u8> unlock_mem("fly_unlock_state");
    SHARE_MEM<POS_TYPE::XYZ> aim_pos_mem("aim_pos");

    in_offboard.Set(0);
    in_unlock.Set(0);
    land_mem.Set(0);
    mode_mem.Set(0);
    unlock_mem.Set(0);
    POS_TYPE::XYZ local_xyz_pos;
    POS_TYPE::XYZ set_pos_data;
    POS_TYPE::XYZ avoid_pos_data;
    POS_TYPE::XYZ aim_pos_data;

    struct
    {
        f64 dx, dy, dz;
    } SPEED;

    auto XYZ_Speed_Lim = [&]()
    {
        SPEED.dx = std::clamp(aim_pos_data.x - local_xyz_pos.x, -all_param.speed_xy_lim, all_param.speed_xy_lim);
        SPEED.dy = std::clamp(aim_pos_data.y - local_xyz_pos.y, -all_param.speed_xy_lim, all_param.speed_xy_lim);

        aim_pos_data.x = local_xyz_pos.x + SPEED.dx;
        aim_pos_data.y = local_xyz_pos.y + SPEED.dy;
    };

    auto XYZ_Range_Lim = [&]()
    {
        set_pos_data.x = std::clamp(set_pos_data.x, all_param.limit_x_min, all_param.limit_x_max);
        set_pos_data.y = std::clamp(set_pos_data.y, all_param.limit_y_min, all_param.limit_y_max);
        set_pos_data.z = std::clamp(set_pos_data.z, all_param.limit_z_min, all_param.limit_z_max);
    };

    auto Get_All_Param = [&]()
    {
        local_xyz_pos = get_pos_data_func();
        set_pos_data = *set_pos_data_mem.Get();
        avoid_pos_data = *avoid_pos_data_mem.Get();

        aim_pos_data = set_pos_data + avoid_pos_data;

        aim_pos_mem.Set(aim_pos_data);
    };



    auto Send_All_Param = [&]()
    {
        now_pos.Set(local_xyz_pos);

        XYZ_Speed_Lim();
        XYZ_Range_Lim();

        set_pos.Set_XYZ(aim_pos_data);
        set_pos.Set_YAW(aim_pos_data.yaw);
    };



    auto Debug = [&]()
    {
        myros.INFO(std::to_string(local_xyz_pos.x) + " " 
        + std::to_string(local_xyz_pos.y) + " " 
        + std::to_string(local_xyz_pos.z) + " " 
        + std::to_string(local_xyz_pos.yaw) + " " 
        );

        myros.INFO(std::to_string(set_pos_data.x) + " " 
        + std::to_string(set_pos_data.y) + " " 
        + std::to_string(set_pos_data.z) + " " 
        + std::to_string(set_pos_data.yaw) + " " 
        );
    };

    using state_type = mavros_msgs::State;
    OFFBOARD<state_type, mavros_msgs::SetMode> offboard("mavros/state", 10, "mavros/set_mode");
    offboard.Connect_PX4();
    set_pos_data.z = all_param.start_z;
    set_pos_data_mem.Set(set_pos_data);
    auto should_enter_offboard = [&]() -> bool
    {
        return (!all_param.auto_offboard && (all_param.auto_offboard_mode ? list.Get<i32>("in_offboard", 0) : (*in_offboard.Get() != 0))) || all_param.auto_offboard == 2;
    };

    auto Offboard = [&]()
    {
        if (should_enter_offboard())  offboard.INOffboard();
    };

    UNLOCK<state_type, mavros_msgs::CommandBool> unlock_s("mavros/cmd/arming");

    auto should_unlock = [&]() -> bool
    {
        return (all_param.unlock_p && (all_param.unlock_mode ? list.Get<i32>("in_unlock", 0) : (*in_unlock.Get() != 0))) || !all_param.unlock_p;
    };

    auto Unlock = [&]()
    {
        state_type state = offboard.Get_State();
        if (should_unlock())  unlock_s.Unlock(state);

        if (state.mode == "OFFBOARD") mode_mem.Set(1);
        else mode_mem.Set(0);

        unlock_mem.Set(state.armed);
    };

    auto Land = [&]()
    {
        land = *land_mem.Get();
        if (land) if (offboard.Land()) land_state_mem.Set(1), myros.Shutdown();
    };


    while (ros::ok())
    {
        RunTick();
        // RunTask("init_Debug", Debug(), 1);

        RunTask("init_Get_All_Param", Get_All_Param(), all_param.fre);
        RunTask("init_Send_All_Param", Send_All_Param(), all_param.fre);
        RunTask("init_spin", ros::spinOnce(), all_param.fre);
        RunTask("init_Land", Land(), 2);
        RunTask("init_Offboard", Offboard(), 2);
        RunTask("init_Unlock", Unlock(), 2);

    }
}
