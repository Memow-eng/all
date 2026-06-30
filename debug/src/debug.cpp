    #include "ros/ros.h"
#include "base/sys/ros/ros.hpp"
#include "base/app/pos/pos_type.hpp"
#include <vector>
#include "base/sys/define/define.hpp"
#include "base/ptc/list/list.hpp"
#include "base/app/share_mem/share_mem.hpp"
#include "base/app/work/work.hpp"
#include "pos_control/pos/pos.hpp"


#include "string"




int main(int argc, char **argv)
{
    MYROS myros(argc, argv, "debug_debug");

    setlocale(LC_ALL,"");

    myros.Wait_Param("yaml_end_debug");

    

    MYLIST list;

    struct PARAM
    {
        i32 fre;
        PARAM(MYLIST &list)
        {
            fre = list.Get<i32>("yaml_print_fre", 2);
        }

    }all_param(list);

    SHARE_MEM<POS_TYPE::XYZ> now_pos_mem("now_pos");
    SHARE_MEM<POS_TYPE::XYZ> mid_pos_mem("set_pos");
    SHARE_MEM<POS_TYPE::XYZ> avoid_pos_mem("avoid_pos");


    SHARE_MEM<u8> mode_mem("fly_mode");
    SHARE_MEM<u8> unlock_mem("fly_unlock_state");
    SHARE_MEM<POS_TYPE::XYZ> aim_pos_mem("aim_pos");
    SHARE_MEM<u8> land_state_mem("land_state");

    struct  DATA
    {
        POS_TYPE::XYZ now_pos, mid_pos, aim_pos, avoid_pos;

        u8 mode;
        u8 unlock;
    };
    DATA all_data  = {};

    auto Get_Data = [&]()
    {
        all_data.now_pos = *now_pos_mem.Get();
        all_data.mid_pos = *mid_pos_mem.Get();
        all_data.mode = *mode_mem.Get();
        all_data.unlock = *unlock_mem.Get();
        all_data.aim_pos = *aim_pos_mem.Get();
        all_data.avoid_pos = *avoid_pos_mem.Get();
    };


    auto Print = [&]()
    {
        myros.INFO("当前坐标: " + 
        std::to_string(all_data.now_pos.x) + ", " +
        std::to_string(all_data.now_pos.y) + ", " +
        std::to_string(all_data.now_pos.z) );


        myros.INFO("目标坐标: " + 
        std::to_string(all_data.mid_pos.x) + ", " +
        std::to_string(all_data.mid_pos.y) + ", " +
        std::to_string(all_data.mid_pos.z) );

        myros.INFO("中间坐标: " +
        std::to_string(all_data.aim_pos.x) + ", " +
        std::to_string(all_data.aim_pos.y) + ", " +
        std::to_string(all_data.aim_pos.z) );

        myros.INFO("避障坐标: " +
        std::to_string(all_data.avoid_pos.x) + ", " +
        std::to_string(all_data.avoid_pos.y) + ", " +
        std::to_string(all_data.avoid_pos.z) );


        std::cout << std::endl;

        myros.INFO("飞行模式: " + std::string(all_data.mode ? "OFFBOARD" : "NO OFFBOARD"));

        myros.INFO("解锁状态: " + std::string(all_data.unlock ? "已解锁" : "未解锁")); 





        // if (*land_state_mem.Get())  myros.Shutdown();

    };




    while (ros::ok())
    {
        RunTick();
        RunTask("debug_spin", ros::spinOnce(), all_param.fre);
        RunTask("debug_get_data", Get_Data(), all_param.fre);
        RunTask("debug_print", Print(), all_param.fre);
    }
};







