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
  

#include "ros/ros.h"
#include "pos_control/pos/pos.hpp"
#include "base/sys/ros/ros.hpp"
#include "base/app/pos/pos_type.hpp"
#include <deque>
#include <functional>
#include <sstream>
#include <vector>
#include <iostream>

/*********上面必调用************* */

int main(int argc, char **argv)
{
    MYROS myros(argc, argv, "pos_control_demo");

    POS pos;

    std::deque<POS_TYPE::XYZ> path1;

    if (argc < 4 || (argc - 1) % 3 != 0)
    {
        std::cerr << "用法: rosrun your_package your_node x1 y1 z1 x2 y2 z2 ..." << std::endl;
        return 1;
    }

    for (int i = 1; i + 2 < argc; i += 3)
    {
        float x = std::stof(argv[i]);
        float y = std::stof(argv[i + 1]);
        float z = std::stof(argv[i + 2]);

        path1.push_back({x, y, z});
    }

    pos.Create_Path("path1", path1);

    myros.INFO("run path1");
    pos.Run_Path("path1");
    myros.INFO("path1 end");

    return 0;
}







