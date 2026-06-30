#pragma once
#include "string"
#include <functional>
#include "ros/ros.h"

using namespace std;



template <typename T>
class MYTOPIC
{
    private:
        string _topic_name;
        uint32_t _topic_size;
        ros::Publisher _pub;
        ros::Subscriber _sub;

        ros::NodeHandle myros_node;


    public:
        MYTOPIC(const string& topic_name, uint32_t topic_size);

        void Send(const T& msg);

        void Get(function<void(const typename T::ConstPtr&)> callback);
};


template <typename T>
MYTOPIC<T>::MYTOPIC(const string& topic_name, uint32_t topic_size) :
    _topic_name(topic_name),
    _topic_size(topic_size)
{
    _pub = myros_node.advertise<T>(_topic_name, _topic_size);
}


template <typename T>
void MYTOPIC<T>::Send(const T& msg) 
{
    _pub.publish(msg);
}


template <typename T>
void MYTOPIC<T>::Get(function<void(const typename T::ConstPtr&)> callback) 
{
    _sub = myros_node.subscribe<T>(_topic_name, _topic_size, callback);
}
