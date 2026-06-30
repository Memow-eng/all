#!/usr/bin/env python3
# coding=utf-8
import posix_ipc
import mmap
import numpy as np
import struct

from dataclasses import dataclass




@dataclass
class share_mems:
    def __init__(self, shm_name, buffer_size = 10):
        self.shm_name = shm_name
        self.shm_obj = None
        self.region = None

        self.buffer_size = buffer_size

        self.read_pointer = 0 
        self.write_pointer = 0 

    def create(self, size=None):
        try:
            self.shm_obj = posix_ipc.SharedMemory(self.shm_name)
            self.region = mmap.mmap(self.shm_obj.fd, self.shm_obj.size)
            # print(f"共享内存 '{self.shm_name}' 已存在，大小为 {self.shm_obj.size}")
        except posix_ipc.ExistentialError:
            if size is None:
                raise RuntimeError(f"共享内存'{self.shm_name}'不存在，且未提供大小参数")
            self.shm_obj = posix_ipc.SharedMemory(self.shm_name, posix_ipc.O_CREAT, size=size)
            self.region = mmap.mmap(self.shm_obj.fd, self.shm_obj.size)
            print(f"新共享内存 '{self.shm_name}' 已创建，大小为 {size}")

    def read_data(self, num_bytes):
        self.region.seek(0)
        data = self.region.read(num_bytes)
        if len(data) != num_bytes:
            raise ValueError(f"读取的数据长度不正确，期望 {num_bytes}，实际 {len(data)}")
        return data

    def write_data(self, data):
        self.region.seek(0) 
        self.region.write(data)

    def close(self):
        self.region.close()

    def trans_to_img(self, size, shape=(320, 240, 3)):
        shape = (shape[1], shape[0], shape[2])  # (宽, 高, 通道) 
        data = self.read_data(size)
        return np.frombuffer(data, dtype=np.uint8).reshape(shape)

    def unlink(self):
        try:
            posix_ipc.unlink_shared_memory(self.shm_name)
            print(f"共享内存 '{self.shm_name}' 已删除")
        except posix_ipc.ExistentialError:
            pass
            print(f"共享内存 '{self.shm_name}' 不存在，无法删除")



    def pack_floats(self, *args):
        return b''.join(struct.pack('f', arg) for arg in args)
    
    def pack_doubles(self, *args):
        return b''.join(struct.pack('d', arg) for arg in args)
    def pack_strings(self, string_list):
        packed_data = []
        for s in string_list:
            encoded = np.frombuffer(s.encode('utf-8'), dtype=np.uint8)
            packed_data.append(struct.pack('I', len(encoded)) + encoded.tobytes())  # 使用tobytes()
        return b''.join(packed_data)

    def unpack_floats(self, data, num_floats):
        floats = []
        for i in range(num_floats):
            floats.append(struct.unpack('f', data[i*4:(i+1)*4])[0])  
        return tuple(floats)
    
    def unpack_double(self, data, num_floats):
        floats = []
        for i in range(num_floats):
            floats.append(struct.unpack('d', data[i*8:(i+1)*8])[0]) 
        return tuple(floats)

    def b_trans_int(self, data1):
        return struct.unpack('i', data1[:4])[0]

    def int_trans_b(self, info):
        return struct.pack('i', info) 
    def unpack_strings(self, data):
        unpacked = []
        offset = 0
        max_offset = len(data)
        while offset < max_offset:
            if max_offset - offset < 4:
                break
            str_length = struct.unpack_from('I', data, offset)[0]
            offset += 4

            if max_offset - offset < str_length:
                break

            str_bytes = data[offset : offset + str_length]
            byte_array = np.frombuffer(str_bytes, dtype=np.uint8)
            decoded_str = byte_array.tobytes().decode('utf-8').strip() 

            if decoded_str:
                unpacked.append(decoded_str)  

            offset += str_length
        return unpacked
    '''.........新版........................'''
    def unpack_double_new(self, data, num_floats):
        return np.frombuffer(data[:num_floats * 8], dtype=np.float64)

    def pack_doubles_new(self, *args):
        return b''.join(map(lambda arg: struct.pack('d', arg), args))

    def create_buffer(self):
        try:
            self.shm_obj = posix_ipc.SharedMemory(self.shm_name)
            self.region = mmap.mmap(self.shm_obj.fd, self.shm_obj.size)
        except posix_ipc.ExistentialError:
            self.shm_obj = posix_ipc.SharedMemory(self.shm_name, posix_ipc.O_CREAT, size=self.buffer_size)
            self.region = mmap.mmap(self.shm_obj.fd, self.shm_obj.size)
            print(f"新共享内存 '{self.shm_name}' 已创建，大小为 {self.buffer_size}")

        self.read_pointer = 0
        self.write_pointer = 0

        self.region.seek(0)
        self.region.write(struct.pack('I', self.read_pointer))  
        self.region.write(struct.pack('I', self.write_pointer)) 

    def write_data_buffer(self, data):
        data_size = len(data)
        data_buffer_size = self.buffer_size - 8 

        self.region.seek(4)
        write_pointer = struct.unpack('I', self.region.read(4))[0]

        remaining_space = data_buffer_size - write_pointer

        if data_size <= remaining_space:
            self.region.seek(write_pointer + 8)
            self.region.write(data)
            new_write_pointer = write_pointer + data_size
        else:
            self.region.seek(write_pointer + 8)
            self.region.write(data[:remaining_space])
            self.region.seek(8)
            self.region.write(data[remaining_space:])
            new_write_pointer = data_size - remaining_space

        new_write_pointer %= data_buffer_size
        self.region.seek(4)
        self.region.write(struct.pack('I', new_write_pointer))

    def read_data_buffer(self, size):
        data = bytearray()
        remaining_size = size
        data_buffer_size = self.buffer_size - 8

        self.region.seek(0)
        read_pointer = struct.unpack('I', self.region.read(4))[0]

        while remaining_size > 0:
            available = data_buffer_size - read_pointer
            chunk_size = min(remaining_size, available)

            self.region.seek(read_pointer + 8)
            data.extend(self.region.read(chunk_size))
            read_pointer += chunk_size
            remaining_size -= chunk_size

            if read_pointer >= data_buffer_size:
                read_pointer -= data_buffer_size

        self.region.seek(0)
        self.region.write(struct.pack('I', read_pointer))

        return bytes(data)
    
    
    
    '''.....................................'''

