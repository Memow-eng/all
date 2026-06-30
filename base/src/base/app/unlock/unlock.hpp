#pragma once
#include "ros/ros.h"
#include "string"
#include "base/sys/define/define.hpp"
#include "base/ptc/topic/topic.hpp"
#include "base/ptc/server/server.hpp"
#include <mavros_msgs/State.h>
#include <mavros_msgs/CommandBool.h>
#include "string"


using namespace std;



template <typename arm_type>
struct SET_ARM
{
    static void Unlock(MYSERVER &server_lock_state)
    {
        
    }
};


template <>
struct SET_ARM<mavros_msgs::CommandBool>
{
    static void Unlock(MYSERVER &server_lock_state)
    {
        mavros_msgs::CommandBool arm_cmd;
        arm_cmd.request.value = true;
        server_lock_state.Send<mavros_msgs::CommandBool>(arm_cmd);
    }
};






template <typename state_type, typename arm_type>
class UNLOCK
{
    public:
        UNLOCK(const string server_name);
        void Unlock(state_type _state_data);

    private:
        MYSERVER _server_set_arm;
};

template <typename state_type, typename arm_type>
UNLOCK<state_type, arm_type>::UNLOCK(const string server_name):
    _server_set_arm (server_name)
{
}

template <typename state_type, typename arm_type>
void UNLOCK<state_type, arm_type>::Unlock(state_type _state_data)
{
    if (_state_data.armed) return;
    std::cout << "waiting arm...." << std::endl;
    SET_ARM<arm_type>::Unlock(_server_set_arm);
}



