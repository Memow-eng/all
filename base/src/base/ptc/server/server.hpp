#pragma once
#include "ros/ros.h"
#include "string"
#include "base/sys/define/define.hpp"
using namespace std;

class MYSERVER
{
    private:
        ros::NodeHandle n;
        ros::ServiceClient client_;
        ros::ServiceServer service_;
        string _name;

    public:

        MYSERVER(const string& name);

        template <typename T>
        u8 Send(T& date);

        template <typename Req, typename Res>
        void Get(bool (*callback)(Req&, Res&));

};



MYSERVER::MYSERVER(const string& name) :
    _name(name)
{

}


template <typename T>
u8 MYSERVER::Send(T& date)
{
    client_ = n.serviceClient<T>(_name);
    client_.waitForExistence();
    bool flag = client_.call(date);
    if(flag)     return 1;
    else         return 0;
}


template <typename Req, typename Res>
void MYSERVER::Get(bool (*callback)(Req&, Res&))
{
    service_ = n.advertiseService(_name, callback);
}





