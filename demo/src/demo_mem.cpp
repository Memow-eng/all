#include "ros/ros.h"
#include "base/sys/ros/ros.hpp"
#include "base/sys/define/define.hpp"

#include "base/app/pos/pos_type.hpp"
#include "base/app/share_mem/share_mem.hpp"

int main(int argc, char **argv)
{
    MYROS myros(argc, argv, "demo_takeoff");

    SHARE_MEM<POS_TYPE::XYZ> share_mem("now_pos"); 

    SHARE_MEM<POS_TYPE::XYZ> set_pos_data_mem("set_pos"); 

    POS_TYPE::XYZ pos_data2;
    pos_data2.x = 1.0;
    pos_data2.y = 2.0;
    pos_data2.z = 3.0;

    while (ros::ok())
    {
        myros.Delay(100);

        POS_TYPE::XYZ pos_data = *share_mem.Get(); 
        std::cout << "Position: " << pos_data.x << " " << pos_data.y << " " << pos_data.z << std::endl;    
        

        set_pos_data_mem.Set(pos_data2);

        std::cout << "Position_SEND: " << pos_data2.x << " " << pos_data2.y << " " << pos_data2.z << std::endl;  

    }

    return 0;
}
