#pragma once


#include "string"
#include <geometry_msgs/PoseStamped.h>
#include "ros/ros.h"
#include "string"
#include "base/sys/define/define.hpp"
#include "base/ptc/topic/topic.hpp"
#include "base/app/pos/pos_type.hpp"
#include <tf/tf.h>
using namespace std;

/****|************************************************************************************************ */
/****v************************不同类型pos的发送************************************************************************ */


template <typename send_type>
struct POS_SET
{
    static void Set(const send_type& msg, MYTOPIC<send_type>& _topic_send_positon)
    {
        cout << "set" << endl;
    }
};


template <>
struct POS_SET<geometry_msgs::PoseStamped>
{
    static void Set(const POS_TYPE::XYZ& xyz, MYTOPIC<geometry_msgs::PoseStamped>& _topic_send_positon)
    {
        f32 yaw_rad = xyz.yaw * M_PI / 180.0;
        tf::Quaternion q = tf::createQuaternionFromYaw(yaw_rad);
        geometry_msgs::PoseStamped msg;
        msg.pose.position.x = xyz.x;
        msg.pose.position.y = xyz.y;
        msg.pose.position.z = xyz.z;

        msg.pose.orientation.x = q.x();
        msg.pose.orientation.y = q.y();
        msg.pose.orientation.z = q.z();
        msg.pose.orientation.w = q.w();

        _topic_send_positon.Send(msg);
    }
};







/****^************************************************************************************************ */
/****|******************************不同类型pos的发送****************************************************************** */







template <typename send_pos_type>
class SET_POS
{
    public:
        SET_POS(const string name_send_pos, const u32 size, const u32 fre);
        void Set_Z(f32 zz);
        void Set_XY(f32 xx, f32 yy);
        void Set_XYZ( POS_TYPE::XYZ xyz);
        void Set_YAW(f32 yaw);

    private:
        MYTOPIC<send_pos_type> _topic_send_positon; 
        POS_TYPE::XYZ _xyz_pos_new;

        ros::Timer _time;

    private:
        void Send_All_Pos(const ros::TimerEvent& event);

};


template <typename send_pos_type>
SET_POS<send_pos_type>::SET_POS(const string name_send_pos, const u32 size, const u32 fre):
    _topic_send_positon(name_send_pos, size)
{
    _time = ros::NodeHandle().createTimer(
        ros::Duration(1 / fre),
        std::bind(&SET_POS<send_pos_type>::Send_All_Pos, this, std::placeholders::_1)
    );
}




template <typename send_pos_type>
void SET_POS<send_pos_type>::Send_All_Pos(const ros::TimerEvent& event)
{
    POS_SET<send_pos_type>::Set(_xyz_pos_new, _topic_send_positon);
}



template <typename send_pos_type>
inline void SET_POS<send_pos_type>::Set_Z(f32 zz)
{
    _xyz_pos_new.z = zz;
}


template <typename send_pos_type>
inline void SET_POS<send_pos_type>::Set_XY(f32 xx, f32 yy)
{
    _xyz_pos_new.x = xx;
    _xyz_pos_new.y = yy;
}


template <typename send_pos_type>
inline void SET_POS<send_pos_type>::Set_XYZ(POS_TYPE::XYZ xyz)
{
    _xyz_pos_new.x = xyz.x;
    _xyz_pos_new.y = xyz.y;
    _xyz_pos_new.z = xyz.z;
}



template <typename send_pos_type>
inline void SET_POS<send_pos_type>::Set_YAW(f32 yaw)
{
    _xyz_pos_new.yaw = yaw;
}



