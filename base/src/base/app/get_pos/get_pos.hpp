#pragma once

#include "ros/ros.h"
#include "string"
#include "base/sys/define/define.hpp"
#include "base/ptc/topic/topic.hpp"
#include "base/app/pos/pos_type.hpp"
#include <geometry_msgs/PoseStamped.h>
#include <tf/tf.h>


using namespace std;
using namespace POS_TYPE;

/****|************************************************************************************************ */
/****v************************不同类型pos的读取************************************************************************ */

template <typename msg_type>
struct POS_EXTRACTOR
{
    static void Extract(const typename msg_type::ConstPtr& msg, XYZ& pos)
    {
        ROS_ERROR("not type");
    }
};


template <>
struct POS_EXTRACTOR<geometry_msgs::PoseStamped>
{
    static void Extract(const geometry_msgs::PoseStamped::ConstPtr& msg, XYZ& pos)
    {
        pos.x = msg->pose.position.x;
        pos.y = msg->pose.position.y;
        pos.z = msg->pose.position.z;

        const geometry_msgs::Quaternion& q = msg->pose.orientation;
        tf::Quaternion quat(q.x, q.y, q.z, q.w);
        pos.yaw = tf::getYaw(quat) * 180.0 / M_PI; 
        pos.ori_x = q.x;
        pos.ori_y = q.y;
        pos.ori_z = q.z;
        pos.orin_w = q.w;
    }
};

/****^************************************************************************************************ */
/****|******************************不同类型pos的读取****************************************************************** */

/****|************************************************************************************************ */
/****v************************发送或不发送到全局************************************************************************ */

struct MODE_SEND {};  
struct MODE_NOSEND {};  

template <typename mode>
struct SENDPOLICY {};

template <>
struct SENDPOLICY<MODE_SEND> 
{
    template <typename send_topic_type>
    static void Send(MYTOPIC<send_topic_type>& send_pos, XYZ& pos_xyz)
    {
        send_topic_type pos;
        pos.x = pos_xyz.x;
        pos.y = pos_xyz.y;
        pos.z = pos_xyz.z;
        send_pos.Send(pos);  
    }
};

template <>
struct SENDPOLICY<MODE_NOSEND> 
{
    template <typename send_topic_type>
    static void Send(MYTOPIC<send_topic_type>& send_pos, XYZ& pos_xyz)
    {



    }
};

/****^************************************************************************************************ */
/****|******************************发送或不发送到全局****************************************************************** */

/****|************************************************************************************************ */
/****v************************main************************************************************************ */

template<typename get_topic_type, typename send_topic_type, typename mode>
class GET_POS
{
public:
    GET_POS(const string& get_topic_name, const u16 get_queue_size, 
            const string& send_topic_name, const u16 send_queue_size);

    XYZ Get_Pos_Data() const;

private:
    MYTOPIC<get_topic_type> get_pos;
    MYTOPIC<send_topic_type> send_pos;
    XYZ pos_xyz;
    string _mode;
};


template<typename get_topic_type, typename send_topic_type, typename mode>
GET_POS<get_topic_type, send_topic_type, mode>::GET_POS(
    const string& get_topic_name, const u16 get_queue_size, 
    const string& send_topic_name, const u16 send_queue_size
)
    : get_pos(get_topic_name, get_queue_size), send_pos(send_topic_name, send_queue_size)
{
    get_pos.Get([this](const typename get_topic_type::ConstPtr& msg) 
    {
        POS_EXTRACTOR<get_topic_type>::Extract(msg, pos_xyz);
        SENDPOLICY<mode>::Send(send_pos, pos_xyz);  
    });
}

template<typename get_topic_type, typename send_topic_type, typename mode>
XYZ GET_POS<get_topic_type, send_topic_type, mode>::Get_Pos_Data() const
{
    return pos_xyz;
}
