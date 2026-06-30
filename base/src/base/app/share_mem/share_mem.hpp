#pragma once

#include <boost/interprocess/shared_memory_object.hpp>
#include <boost/interprocess/mapped_region.hpp>
#include <iostream>
#include <cstring>
#include <memory>

namespace bip = boost::interprocess;

template <typename T, std::size_t size = 1024>
class SHARE_MEM 
{
    public:
        SHARE_MEM(const std::string& name);
        ~SHARE_MEM();
        T* Get();

        void Set(const T& data);

        void ReadBuffer(void* out, std::size_t buffer_size); 

    private:
        std::string shm_name_;
        bool create_mode_;
        std::unique_ptr<bip::shared_memory_object> shm_obj_;
        std::unique_ptr<bip::mapped_region> region_;
        T* data_ = nullptr;

        std::size_t buffer_size_ = size; 
        std::size_t data_buffer_size_ = buffer_size_ - 8; // 减去读写指针
};


template <typename T, std::size_t size>
SHARE_MEM<T, size>::SHARE_MEM(const std::string& name)
    : shm_name_(name)
{
    bool create = false;

    try
    {
        bip::shared_memory_object shm_obj(bip::open_only, shm_name_.c_str(), bip::read_write);
        create = false; 
    }
    catch (const bip::interprocess_exception&)
    {
        create = true;  
    }

    if (create) 
    {
        shm_obj_ = std::make_unique<bip::shared_memory_object>(bip::create_only, shm_name_.c_str(), bip::read_write);
        shm_obj_->truncate(sizeof(T)); 

        region_ = std::make_unique<bip::mapped_region>(*shm_obj_, bip::read_write);

        data_ = static_cast<T*>(region_->get_address());
        std::memset(data_, 0, sizeof(T));  

        // 初始化读写指针
        u8* bytes = reinterpret_cast<u8*>(data_);
        std::memset(bytes, 0, 8);

        std::cout << shm_name_ << "  创建" << std::endl;
    } 
    else 
    {
        shm_obj_ = std::make_unique<bip::shared_memory_object>(bip::open_only, shm_name_.c_str(), bip::read_write);
        region_ = std::make_unique<bip::mapped_region>(*shm_obj_, bip::read_write);
        data_ = static_cast<T*>(region_->get_address());

        std::cout << shm_name_ << "  已存在" << std::endl;
    }
}

template <typename T, std::size_t size>
SHARE_MEM<T, size>::~SHARE_MEM()
{
    if (shm_obj_) 
    {
        bip::shared_memory_object::remove(shm_name_.c_str());
    }
}

template <typename T, std::size_t size>
T* SHARE_MEM<T, size>::Get()
{
    return data_;
}

template <typename T, std::size_t size>
void SHARE_MEM<T, size>::Set(const T& data)
{
    std::memcpy(data_, &data, sizeof(T)); 
}

/*..........新版.............................................*/
template <typename T, std::size_t size>
void SHARE_MEM<T, size>::ReadBuffer(void* out_data, std::size_t buffer_size)
{
    u8* buffer = reinterpret_cast<u8*>(data_);
    u32* read_ptr_ptr = reinterpret_cast<u32*>(buffer);
    u32 read_ptr = *read_ptr_ptr;

    const u8* src = buffer + 8;
    u8* out_ptr = reinterpret_cast<u8*>(out_data);
    std::size_t remaining_size = buffer_size;
    const std::size_t buf_size = data_buffer_size_;

    while (remaining_size > 0)
    {
        std::size_t available = buf_size - read_ptr;
        std::size_t chunk_size = std::min(remaining_size, available);

        std::memcpy(out_ptr, src + read_ptr, chunk_size);

        read_ptr += chunk_size;
        if (read_ptr >= buf_size)
            read_ptr = 0;

        out_ptr += chunk_size;
        remaining_size -= chunk_size;
    }

    *read_ptr_ptr = read_ptr;
}



