#include "ros/ros.h"
#include "pos_control/pos/pos.hpp"
#include "base/sys/ros/ros.hpp"
#include "base/app/pos/pos_type.hpp"
#include <deque>
#include <functional>



int main(int argc, char **argv)
{
    MYROS myros(argc, argv, "pos_control_land");

    POS pos;

    for(int i = 0; i < 10; i++)
    {
        pos.Land(1);
    }
    myros.INFO("land ok");
};







