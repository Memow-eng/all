#pragma once

#include "string"

using namespace std;

class MYLIST
{
    private:

    public:
        // 设置
        template <typename T>
        bool Send(const string& name, const T& value);

        // 获取 
        template <typename T>
        T Get(const string& name, const T& default_value);

        // 删除 参数
        bool Delete(const string& name);
};



template <typename T>
bool MYLIST::Send(const string& name, const T& value)
{
    for(short i = 0; i < 10; i++)
    {
        ros::param::set(name, value);  
        T check_value;
        if (ros::param::get(name, check_value) && check_value == value) return true;
        ros::Duration(0.1).sleep();
    }
    return false; 
}

template<typename T>
T MYLIST::Get(const string& name, const T& default_value)
{
    T value = default_value;
    if (ros::param::get(name, value)) return value;

    return default_value;  
}




bool MYLIST::Delete(const string& name)
{
    return ros::param::del(name); 
}

