#pragma once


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

#include "pos_control/pos/pos.hpp"



/*..........avoid_set_pos.....................................................................*/
class avoid_set_pos
{
    public:
        avoid_set_pos();
        void set_pos(f64 x, f64 y, f64 z = NC);
        void clear();

    private:
        SHARE_MEM<POS_TYPE::XYZ> share_avoidpos;
        SHARE_MEM<POS_TYPE::XYZ> share_setpos;

        POS_TYPE::XYZ _set_avoid_data;
        POS_TYPE::XYZ _set_pos_data;

    private:
        void get_avoid_pos(f64 x, f64 y, f64 z);

};

avoid_set_pos::avoid_set_pos()
    : share_avoidpos("avoid_pos"), share_setpos("set_pos")
{
    _set_avoid_data = {0.0, 0.0, 0.0};
    share_avoidpos.Set(_set_avoid_data);
}

void avoid_set_pos::get_avoid_pos(f64 x, f64 y, f64 z)
{
    _set_pos_data = *share_setpos.Get();

    if (x != NC) _set_avoid_data.x = x - _set_pos_data.x;
    if (y != NC) _set_avoid_data.y = y - _set_pos_data.y;
    if (z != NC) _set_avoid_data.z = z - _set_pos_data.z;
}

void avoid_set_pos::set_pos(f64 x, f64 y, f64 z)
{
    get_avoid_pos(x, y, z);
    share_avoidpos.Set(_set_avoid_data);
}

void avoid_set_pos::clear()
{
    _set_avoid_data = {0.0, 0.0, 0.0};
    share_avoidpos.Set(_set_avoid_data);
}
/*.............avoid_set_pos..................................................................*/
