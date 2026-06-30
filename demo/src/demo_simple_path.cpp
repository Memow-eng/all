#include "ros/ros.h"
#include "pos_control/pos/pos.hpp"
#include "base/sys/ros/ros.hpp"
#include "base/app/pos/pos_type.hpp"
#include <deque>
#include <functional>
/*********上面必调用************* */



/*
PS:  path
*/
  

int main(int argc, char **argv)
{
    MYROS myros(argc, argv, "pos_sontrol_demo");

    POS pos;

    std::deque <POS_TYPE::XYZ> path1 = 
    {
        // {0.0, 0.0, NC},
        {2, 0, NC},
        {0.0, 0.0, NC},
    };
    std::deque <POS_TYPE::XYZ> path2 = 
    {
        {0.0, 0.0, 2},
        {-1.0, 0.0, NC},
        {-1.0, -1.0, NC},
        {0.0, -1.0, 1}
    };

    // /*********起飞****************************************** */
    // pos.Take_Off(2, 0.7);

    // /*********转yaw****************************************** */
    // pos.Check_YAW(30);

    /*********固定路径****************************************** */
    pos.Create_Path("path1", path1);

    myros.INFO("run path1");
    pos.Run_Path("path1");
    myros.INFO("path1 end");

    // /*********满足一定条件才运行的路径****************************************** */
    // std::function<bool()> condition1 = [&]() -> bool
    // {
    //     u8 data = pos.Select_Path("condition1", 1);
    //     myros.INFO("data: "+ std::to_string( data));
    //     if (data) 
    //     {
    //         u8 num = 0;
    //         while (num++ < 10)
    //         {
    //             myros.INFO("condition1: "+ std::to_string(num));
    //             myros.Delay(500);
    //         }
    //         return num > 10;
    //     }
    //     return 1;
    // };
    // pos.Create_Path("path2", path1, condition1);


    // myros.INFO("run path2");
    // pos.Run_Path("path2");
    // myros.INFO("path2 end");

    // /*********动态改变的路径****************************************** */
    // static u8 flag = 1;

    // std::function<void()> change1 = [&]()
    // {
    //     static u8 num = 0;
    //     myros.INFO("in "+ std::to_string(num++));
    //     pos.Select_Clear("condition1");

    //     if (flag == 1) pos.Update_Path("path3", path2, condition1);
    //     else if (flag == 2)pos.Update_Path("path3", path1, condition1);

    //     flag++;
    // };

    // pos.Create_Path("path3", path1);

    // myros.INFO("run path3");
    // pos.Run_Path("path3", change1);
    // myros.INFO("path3 end");
    

    /*********降落****************************************** */
    // pos.Land(1);
    // myros.INFO("land ok");
};







