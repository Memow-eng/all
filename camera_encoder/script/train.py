#!/usr/bin/env python3
# coding=utf-8

import os
import subprocess 
import base64
import re
from multiprocessing import Process
from itertools import permutations, combinations
import shutil
import numpy as np

'''......寻找文件.........................................................................'''
current_dir = os.path.dirname(os.path.abspath(__file__))

# 文档路径
dir_path = os.path.abspath(os.path.join(current_dir, '../../../image_coder/train'))

# 输出训练运行文档路径
p_temp_path = os.path.join(current_dir, '__temp__/p_temp')

'''......提取数据........................................................................'''
data_dict = {}

keys = ['type', 'pre_method', 'loss', 
        'optimization', 'constraint',
        'time', 'out', 'is_out_image', 'train_num',
        'fre'
        ]

for file_name in os.listdir(dir_path):
    file_path = os.path.join(dir_path, file_name)

    if not os.path.isfile(file_path):
        continue

    file_key = file_name.replace('-', '_').replace('.', '_')

    try:
        with open(file_path, 'r', encoding='utf-8') as file:
            current_key = None
            for line in file:
                line = line.split('#', 1)[0].split('//', 1)[0].split(';', 1)[0].strip()

                if not line: 
                    continue

                for key in keys:
                    if line.startswith(f"{key}:"):
                        current_key = f"{file_key}_{key}"
                        value = line.split(':', 1)[1].strip()
                        data_dict.setdefault(current_key, []).append(value)
                        break
                else:
                    if current_key and line:
                        data_dict[current_key][-1] += f" {line}"

    except FileNotFoundError:
        print(f"文件未找到: {file_path}")
    except Exception as e:
        print(f"读取文件时发生错误: {e}")

# for key, value in data_dict.items():
#     print(f"{key}: {value}")


'''......训练配置........................................................................'''

'''......组合方法......'''
pattern = r'(\w+)'


key_type = f"{file_key}_type"

methods_type = data_dict[key_type][0]

matches_type = re.findall(pattern, methods_type)


os.makedirs(p_temp_path, exist_ok=True)


'''.......模板........................................................'''

base_method_temp = "base_method: "
time_temp = "time: "

fre_temp = "fre: "

out1 = 'out:'

out2 = 'is_out_image:'

'''.......文档内容........................................................'''


content_all = None

time_data = None

base_method_data = None

out_data = None
is_out_image_data = None

train_num = None

fre = None

'''.......time........................................................'''
key_time = f"{file_key}_time"


time_data = data_dict[key_time][0]


'''.....................fre.......................................'''

# key_fre = f"{file_key}_fre"
# time_data = data_dict[key_fre][0]




'''.......out and img........................................................'''
key_out = f"{file_key}_out"

out_data = out1 + data_dict[key_out][0]



key_is_out_image = f"{file_key}_is_out_image"

is_out_image_data = out2 + data_dict[key_is_out_image][0]



# print(out_data, is_out_image_data)


'''.......constraint........................................................'''

key_constraint = f"{file_key}_constraint"

time_constraint = data_dict[key_constraint][0]


# numbers = re.findall(r'(\d+)', time_constraint)

numbers = re.findall(r'\((\d+,\s*\d+|\d+)\)', time_constraint)

all_numbers = []

for item in numbers:
    if ',' in item:
        item_values = item.split(',')
        all_numbers.extend([int(item_values[0]), int(item_values[1])])
    else:

        all_numbers.append(int(item))

# print(all_numbers)

# numbers = re.findall(r'\((\d+), (\d+)\)', time_constraint)

# all_numbers = [num for pair in numbers for num in pair]
# print("all_numbers:", all_numbers)

# for i, num in enumerate(all_numbers):
#     print(f"num[{i}] = {num}")

'''.......训练方法数量........................................................'''
key_train_num = f"{file_key}_train_num"
train_num_data = data_dict[key_train_num][0]

train_num_data = re.findall(r'\d+', train_num_data)
train_num_data = list(map(int, train_num_data))

if train_num_data == []:
    train_num_data = [10000, 1, 1]
if len(train_num_data) < 3:
    train_num_data = [train_num_data[0], 1, 1]



'''.......创建训练运行文档........................................................'''

'''............排序  需要改............................................'''

def arrange(methods, train_num_data, key_type):
    all_combinations = []
    
    if key_type in ['color_rcg', 'color_rcg, edge_rcg', 'qr_rcg_numberlimit']:
        methods.append("hsv") 
    elif key_type == 'edge_rcg':
        methods.append("to_canny") 

    if train_num_data[0] == 10000 and train_num_data[1] == 1 and train_num_data[2] == 1:
        for r in range(1, len(methods) + 1): 
            for comb in combinations(methods, r):
                for perm in permutations(comb): 
                    perm = list(perm)
                 
                    if key_type in ['color_rcg', 'color_rcg, edge_rcg', 'qr_rcg_numberlimit'] and "hsv" in perm:
                        hsv_index = perm.index("hsv")
                        if any(perm.index(t) < hsv_index for t in ["m_dl", "m_ed", "f_mb", "m_op", "f_gb", "f_br", "f_btr", "f_bx"] if t in perm):
                            continue
                    elif key_type == 'edge_rcg' and "to_canny" in perm:
                        to_conny_index = perm.index("to_canny")
                        if any(perm.index(t) < to_conny_index for t in ["m_ed", "f_mb", "m_op"] if t in perm):
                            continue
                    
                    if key_type == 'color_rcg':
                        all_combinations.append(perm + ["pixel_area"])
                    elif key_type == 'color_rcg, edge_rcg':
                        all_combinations.append(perm + ["edge_area"])
                    elif key_type == 'edge_rcg':
                        all_combinations.append(perm + ["edge_area"])
                    elif key_type == 'qr_rcg_numberlimit':
                        all_combinations.append(perm + ["edge_area"])
    else:
        for r in range(1, len(methods) + 1): 
            for comb in combinations(methods, r):
                for perm in permutations(comb): 
                    perm = list(perm)
                    
                    if key_type in ['color_rcg', 'color_rcg, edge_rcg', 'qr_rcg_numberlimit'] and "hsv" in perm:
                        hsv_index = perm.index("hsv")
                        if any(perm.index(t) < hsv_index for t in ["m_dl", "m_ed", "f_mb", "m_op", "f_gb", "f_br", "f_btr", "f_bx"] if t in perm):
                            continue
                    elif key_type == 'edge_rcg' and "to_canny" in perm:
                        to_conny_index = perm.index("to_canny")
                        if any(perm.index(t) < to_conny_index for t in ["m_ed", "f_mb", "m_op"] if t in perm):
                            continue
                    
                    if key_type == 'color_rcg':
                        result = perm + ["pixel_area"]
                    elif key_type == 'color_rcg, edge_rcg':
                        result = perm + ["edge_area"]
                    elif key_type == 'edge_rcg':
                        result = perm + ["edge_area"]
                    elif key_type =='qr_rcg_numberlimit':
                        result = perm + ["edge_area"]                  


                    if len(result) == int(train_num_data[0]) + 2:
                        all_combinations.append(result)
    
    if key_type in ['color_rcg', 'color_rcg, edge_rcg', 'qr_rcg_numberlimit']:
        all_combinations = [comb for comb in all_combinations if "hsv" in comb]
    elif key_type == 'edge_rcg':
        all_combinations = [comb for comb in all_combinations if "to_canny" in comb]
    
    split_data = np.array_split(all_combinations, train_num_data[1])
    selected_data = split_data[train_num_data[2] - 1] if 0 <= train_num_data[2] - 1 < len(split_data) else []
    
    return list(selected_data)


'''............排序  需要改............................................'''

'''............文档模板  需要改............................................'''




f_gb = 'f_gb[1, 1]'
f_br = 'f_br[1]'
hsv_data = 'hsv[(0, 0, 0), (255, 255, 255)]'
to_canny_data = 'to_canny[0, 255]'
f_mb_data = 'f_mb[1]'
f_btr_data = 'f_btr[1, 75, 75]'
f_bx_data = 'f_bx[1]'
ct_ch_data = 'ct_ch[1, 1]'
m_dl_data = 'm_dl[1]'
m_ed_data = 'm_ed[1]'
m_op_data = 'm_op[1]'
m_cs_data = 'm_cs[1]'
m_gd_data = 'm_gd[1]'
m_th_data = 'm_th[1]'
m_bh_data = 'm_bh[1]'
m_thg_data = 'm_thg[]'
to_gray_data = 'to_gray[]'
qr_area_data = 'qr_area[]'


'''............文档模板   需要改............................................'''


base_method_dict_pixel_area = {}


key_base_method = f"{file_key}_pre_method"
pattern = r'\s*,\s*'  
methods_str = data_dict[key_base_method][0]


methods = re.split(pattern, methods_str)  


type_data = data_dict[key_type][0]


all_combinations = arrange(methods, train_num_data, type_data)



for comb in all_combinations:
    base_method_data = []
    
    for item in comb:
        '''...需要改...'''
        if item == 'f_gb':
            base_method_data.append(f_gb)
        elif item == 'f_br':
            base_method_data.append(f_br)
        elif item == 'hsv':
            base_method_data.append(hsv_data)
        elif item == 'to_canny':
            base_method_data.append(to_canny_data)
        elif item == 'f_mb':
            base_method_data.append(f_mb_data)
        elif item == 'f_btr':
            base_method_data.append(f_btr_data)
        elif item == 'f_bx':
            base_method_data.append(f_bx_data)
        elif item == 'ct_ch':
            base_method_data.append(ct_ch_data)
        elif item == 'm_dl':
            base_method_data.append(m_dl_data)
        elif item == 'm_ed':
            base_method_data.append(m_ed_data)
        elif item == 'm_op':
            base_method_data.append(m_op_data)
        elif item == 'm_cs':
            base_method_data.append(m_cs_data)
        elif item == 'm_gd':
            base_method_data.append(m_gd_data)
        elif item == 'm_th':
            base_method_data.append(m_th_data)
        elif item == 'm_bh':
            base_method_data.append(m_bh_data)
        elif item == 'm_thg':
            base_method_data.append(m_thg_data)
        elif item =='to_gray':
            base_method_data.append(to_gray_data)
        elif item == 'qr_area':
            base_method_data.append(qr_area_data)
        


        '''...需要改...'''


    '''...需要改...'''

    if type_data == 'color_rcg':
        pixel_area_value = f'pixel_area[({all_numbers[0]}), ({all_numbers[2]}, {all_numbers[3]}), ({all_numbers[4]}, {all_numbers[5]})]'
        base_method_data.append(pixel_area_value) 
    elif type_data == 'color_rcg, edge_rcg':
        edge_area_value = f'edge_area[({all_numbers[0]}, {all_numbers[1]}), ({all_numbers[6]}, {all_numbers[7]}), (0.01), ({all_numbers[2]}, {all_numbers[3]}), ({all_numbers[4]}, {all_numbers[5]})]'
        base_method_data.append(edge_area_value) 
    elif type_data == 'edge_rcg':
        edge_area_value = f'edge_area[({all_numbers[0]}, {all_numbers[1]}), ({all_numbers[6]}, {all_numbers[7]}), (0.01), ({all_numbers[2]}, {all_numbers[3]}), ({all_numbers[4]}, {all_numbers[5]})]'
        base_method_data.append(edge_area_value)    
             
    elif type_data == 'qr_rcg_numberlimit':
        edge_area_value = f'edge_area[({all_numbers[0]}, {all_numbers[1]}), ({all_numbers[6]}, {all_numbers[7]}), (0.01), ({all_numbers[2]}, {all_numbers[3]}), ({all_numbers[4]}, {all_numbers[5]}), (3)]'
        base_method_data.append(edge_area_value)   

    

    '''...需要改...'''

    file_path = os.path.join(p_temp_path, f"train_{'_'.join(comb)}")

    content_all = (
        time_temp + time_data + "\n\n"
        + base_method_temp + ", ".join(base_method_data) + "\n\n"  
        + fre_temp + data_dict.get(f"{file_key}_fre", ["30"])[0] + "\n\n"  # 新增帧率写入
        + out_data + "\n\n"
        + is_out_image_data
    )

    with open(file_path, "w") as f:
        f.write(content_all)


    
'''.......开启运行文件........................................................'''
def run_process(file_path):
    process = subprocess.Popen(['python3', file_path])
    try:
        process.wait()
    except KeyboardInterrupt:
        process.terminate() 
        process.wait() 



trian_run_path = os.path.join(current_dir, 'train_run.py')



py_temp_path = os.path.join(current_dir, '__temp__/py_temp')


run_process(trian_run_path)
# try:
#     run_process(trian_run_path)
# except OSError as e:
#     print(f"发生错误：{e}")
#     if os.path.exists(p_temp_path):
#         shutil.rmtree(p_temp_path)
#         shutil.rmtree(py_temp_path)
# finally:
#     if os.path.exists(p_temp_path):
#         shutil.rmtree(py_temp_path)
#         shutil.rmtree(p_temp_path)



