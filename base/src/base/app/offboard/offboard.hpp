#pragma once

#include "ros/ros.h"
#include "string"
#include "base/sys/define/define.hpp"
#include "base/ptc/topic/topic.hpp"
#include "base/ptc/server/server.hpp"
#include <mavros_msgs/SetMode.h>
#include <mavros_msgs/State.h>


#include "string"


using namespace std;


template <typename set_type>
struct SET_MODE
{
    static void Set_Offboard()
    {

    }
    template <typename state_type>
    static u8 Set_Land(MYSERVER& server, state_type & state)
    {
        return 0;
    }
};


template<>
struct SET_MODE<mavros_msgs::SetMode>
{
    static void Set_Offboard(MYSERVER& server)
    {
        mavros_msgs::SetMode _set_mode;
        _set_mode.request.custom_mode = "OFFBOARD";

        server.Send(_set_mode);

        if (_set_mode.response.mode_sent)     std::cout << "[INFO] offboard send OK, wait in_offboard mode" << std::endl;
    }
    template <typename state_type>
    static u8 Set_Land(MYSERVER& server, state_type & state)
    {
        mavros_msgs::SetMode _set_mode;
        _set_mode.request.custom_mode = "AUTO.LAND";
        server.Send(_set_mode);
        if (state.mode == "AUTO.LAND")     return 1;
        return 0;
    }
};








template <typename state_type, typename set_type>
class OFFBOARD
{
    public:
        OFFBOARD(const string state_name, const u16 size, const string server_name);
        void INOffboard();
        void Connect_PX4();
        state_type Get_State() const;
        u8 Land();

    private:
        MYTOPIC<state_type> _state;
        state_type _state_data;
        MYSERVER _server_Set_mode;
};



template <typename state_type, typename set_type>
OFFBOARD<state_type, set_type>::OFFBOARD(const string state_name, const u16 size, const string server_name):
    _state(state_name, size), _server_Set_mode(server_name)
{
    _state.Get([this](const typename state_type::ConstPtr& msg) 
    {
        _state_data = *msg;
    });
}

template <typename state_type, typename set_type>
void OFFBOARD<state_type, set_type>::INOffboard()
{
    if (_state_data.mode == "OFFBOARD")  return;
    
    SET_MODE<set_type>::Set_Offboard(_server_Set_mode);
}


template <typename state_type, typename set_type>
void OFFBOARD<state_type, set_type>::Connect_PX4()
{
    while(ros::ok() && !_state_data.connected)
    {
        ROS_INFO("Waiting px4 connection...");
        ros::WallDuration(0.1).sleep();
        ros::spinOnce();
    }
}

template <typename state_type, typename set_type>
state_type OFFBOARD<state_type, set_type>::Get_State() const
{
    return _state_data;
}

template <typename state_type, typename set_type>
u8 OFFBOARD<state_type, set_type>::Land()
{
    return SET_MODE<set_type>::template Set_Land<state_type>(_server_Set_mode, _state_data);
}