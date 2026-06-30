#include <ros/ros.h>
#include "base/sys/ros/ros.hpp"
#include "base/sys/define/define.hpp"
#include "base/ptc/list/list.hpp"
#include "base/ptc/server/server.hpp"

#include <vector>

class CLOUD_CL
{
    private:
        std::vector<pointcloudfilter*> filters_; 

    public:
        ~CLOUD_CL();
        void Fil_Reg(const std::vector<pointcloudfilter*>& filters);
        pcl::PointCloud<pcl::PointXYZ>::Ptr Fil_Run(pcl::PointCloud<pcl::PointXYZ>::Ptr cloud);
};

void CLOUD_CL::Fil_Reg(const std::vector<pointcloudfilter*>& filters)
{
    filters_ = filters;
}

pcl::PointCloud<pcl::PointXYZ>::Ptr CLOUD_CL::Fil_Run(pcl::PointCloud<pcl::PointXYZ>::Ptr cloud)
{
    pcl::PointCloud<pcl::PointXYZ>::Ptr filtered_cloud = cloud;
    for (auto& filter : filters_)
    {
        filtered_cloud = filter->Filter(filtered_cloud);
    }
    return filtered_cloud;
}

CLOUD_CL::~CLOUD_CL()
{
    for (auto& filter : filters_)
    {
        delete filter;
    }
}
