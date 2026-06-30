#pragma once

#include "base/sys/define/define.hpp"
#include "ros/ros.h"


namespace POS_TYPE
{
    struct XYZ
    {
        f64 x, y, z, yaw, ori_x, ori_y, ori_z, orin_w;

        XYZ() : x(0.0), y(0.0), z(0.0), yaw(0.0), ori_x(0.0), ori_y(0.0), ori_z(0.0), orin_w(0.0) {}

        XYZ(f64 x_, f64 y_, f64 z_) :
                x(x_), y(y_), z(z_), yaw(0.0), ori_x(0.0), ori_y(0.0), ori_z(0.0), orin_w(0.0) {}


        XYZ(f64 x_, f64 y_, f64 z_, f64 yaw_, f64 ori_x_, f64 ori_y_, f64 ori_z_, f64 orin_w_)
            : x(x_), y(y_), z(z_), yaw(yaw_), ori_x(ori_x_), ori_y(ori_y_), ori_z(ori_z_), orin_w(orin_w_) {}


        XYZ operator+(const XYZ& other) const 
        {
            return {x + other.x, y + other.y, z + other.z, yaw + other.yaw, ori_x + other.ori_x, ori_y + other.ori_y, ori_z + other.ori_z, orin_w + other.orin_w};
        }

        XYZ operator-(const XYZ& other) const
        {
            return {x - other.x, y - other.y, z - other.z, yaw - other.yaw, ori_x - other.ori_x, ori_y - other.ori_y, ori_z - other.ori_z, orin_w - other.orin_w};
        }   
        bool operator==(const XYZ& other) const 
        {
            const f64 eps = 1e-4;
            return std::fabs(x - other.x) < eps && std::fabs(y - other.y) < eps && std::fabs(z - other.z) < eps;
        }
        // xy
        bool operator<(const XYZ& rhs) const 
        {
            constexpr float EPS = 1e-4f; 

            if (std::fabs(x - rhs.x) > EPS) return x < rhs.x;
            if (std::fabs(y - rhs.y) > EPS)  return y < rhs.y;

            return false; 
        }


    };

    struct XYZ_CLOUD
    {
        f64 x, y, z;

        XYZ_CLOUD operator+(const XYZ_CLOUD& other) const 
        {
            return {x + other.x, y + other.y, z + other.z};
        }

        XYZ_CLOUD operator-(const XYZ_CLOUD& other) const
        {
            return {x - other.x, y - other.y, z - other.z};
        }   
    };


}