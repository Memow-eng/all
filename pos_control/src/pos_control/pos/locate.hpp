#pragma once

#include "ros/ros.h"
#include "base/sys/define/define.hpp"
#include <deque>
#include <unordered_map>
#include "base/app/pos/pos_type.hpp"
#include "base/app/pid/pid.hpp"
#include "base/app/share_mem/share_mem.hpp"


using namespace POS_TYPE;

class locate_
{
    public:
        virtual XYZ handle(XYZ xyz) = 0;
        virtual ~locate_() {}
};

class select_locate 
{
    private:
        locate_ & _locate;
    public:
        select_locate(locate_& locate) : _locate(locate) {}
        XYZ run(XYZ xyz) 
        {
            return _locate.handle(xyz);
        }
};

class pid_locate: public locate_
{
    private:
        pid pid_x;
        pid pid_y;
        pid pid_z;
        SHARE_MEM<POS_TYPE::XYZ> now_pos;


    private:
        POS_TYPE::XYZ new_pos_data;

    public:
        pid_locate(f64 p, f64 i, f64 d, 
            f64 in_range_min1, f64 in_range_max1, f64 out_range_min1, f64 out_range_max1,
            f64 in_range_min2, f64 in_range_max2, f64 out_range_min2, f64 out_range_max2,
            f64 in_range_min3, f64 in_range_max3, f64 out_range_min3, f64 out_range_max3
            ):
            pid_x(p, i, d, in_range_min1, in_range_max1, out_range_min1, out_range_max1),
            pid_y(p, i, d, in_range_min2, in_range_max2, out_range_min2, out_range_max2), 
            pid_z(p, i, d, in_range_min3, in_range_max3, out_range_min3, out_range_max3),
            now_pos("now_pos"){}

        XYZ handle(XYZ xyz)
        {
            xyz.x = pid_x.get_output_pos(xyz.x);
            xyz.y = pid_y.get_output_pos(xyz.y);
            xyz.z = pid_z.get_output_pos(xyz.z);

            return xyz;
        }

};


locate_* use_pid( f64 p, f64 i, f64 d, 
            f64 in_range_min1, f64 in_range_max1, f64 out_range_min1, f64 out_range_max1,
            f64 in_range_min2, f64 in_range_max2, f64 out_range_min2, f64 out_range_max2,
            f64 in_range_min3, f64 in_range_max3, f64 out_range_min3, f64 out_range_max3
            )
{
    return new pid_locate(p, i, d, 
            in_range_min1, in_range_max1, out_range_min1, out_range_max1,
            in_range_min2, in_range_max2, out_range_min2, out_range_max2,
            in_range_min3, in_range_max3, out_range_min3, out_range_max3
            );
}

