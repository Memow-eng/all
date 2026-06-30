#!/usr/bin/env python3
# coding=utf-8

import rospy
from app_path import share_mems
from camera_path import show_image, img_cl, img_run_cl, img_trans
from app_path import check_params
import time
from tqdm import tqdm

from collections import defaultdict
from collections import OrderedDict
import random
import os
import re


check_params(rospy.get_param('yawl_img_end', default=0))

img_w = rospy.get_param('yawl_img_size/w', default=320)
img_h = rospy.get_param('yawl_img_size/h', default=240)
fre = rospy.get_param('yawl_img_fre', default=30)

share = share_mems("image")
share.create()

show = show_image()

frames = []

flag = 0

current_dir = os.path.dirname(os.path.abspath(__file__))

# 提前有的参数地址
dir_path = os.path.abspath(os.path.join(current_dir, '../../../image_coder/train/start_p'))
if not os.path.exists(dir_path):
    os.makedirs(dir_path)



name = ''
name2 = 'None'
top = None
sorted_scores = None
all_param = []





for i in tqdm(range(1), desc="提取帧", ncols=100):
    img = share.trans_to_img(img_w * img_h * 3, shape=(img_w, img_h, 3))

    frames.append(img.copy()) 

    time.sleep(1 / fre)




def get_frame(frame_index):
    if 0 <= frame_index < len(frames):
        return frames[frame_index]
    else:
        print(f"帧 {frame_index} 不存在")
        return None





def Get_param_one(dick, max_len, top=1, mode='random'):
    if len(dick) > top:
        sorted_scores = sorted(dick.items(), key=lambda x: x[1], reverse=True) 
        threshold = sorted_scores[top - 1][1]
        dick = {k: v for k, v in dick.items() if v >= threshold}

    if mode == 'random':
        if len(dick) > max_len:
            selected_keys = random.sample(dick.keys(), max_len)
            dick = {k: dick[k] for k in selected_keys}  
    elif mode == 'avg':
        if len(dick) > max_len:
            sorted_scores = sorted(dick.items(), key=lambda x: x[1])  # 从小到大排序
            step = len(sorted_scores) // max_len
            selected_keys = {sorted_scores[min(i * step + step // 2, len(sorted_scores) - 1)][0] for i in range(max_len)}
            dick = {k: dick[k] for k in selected_keys}  

    return dick

def find_start_p(**k):
    name = k.get("name", None)
    dir_path = k.get("dir_path", None)

    
    

    for file_name in os.listdir(dir_path):
        file_path = os.path.join(dir_path, file_name)

        data_tuple = []
        data_list = [] 

        # print(f"打开文件: {file_name}")
        with open(file_path, "r") as f:
            for line in f:
                line = line.split('--')[0].strip()
                line = line.strip()
                
                data_tuple = eval(line) 
                data_list.append(data_tuple)
                # print("读取数据:", data_tuple)

        if name == file_name and data_tuple != []:

            return data_list
    return 0



def sub_name(n2):
    words = n2.split('_') 
    unique_words = []
    
    for word in words:
        if word not in unique_words:
            unique_words.append(word)
    
    return '_'.join(unique_words)



def use_param(n2, line):
    param = eval(line)
    
    ####### 需要改
    tokens = re.findall(r'(hsv|f_gb|f_br)', n2)
    
    for i, token in enumerate(tokens):
        if len(tokens) == 1:
            group = param
        else:
            group = param[i]
        
        #####需要添加
        if token == 'hsv':
            lower = (group[0], group[1], group[2])
            upper = (group[3], group[4], group[5])
            ir.set_step_params(hsv_range_limit={"lower": lower, "upper": upper})
        
        elif token == 'f_gb':
            ir.set_step_params(filter_gaussianblur={"kernel": group[0], "sigmaX": group[1]})
        
        elif token == 'f_br':
            ir.set_step_params(filter_blur={"k": group[0]})






hsv = {}
hsv_all = defaultdict(float) 
hsv_all2 = defaultdict(float) 


def hsv_iteration(**k):
    global hsv
    hsv = {}

    # 表示当前帧的索引
    i = k.get("i", 0)

    # 进度条
    progress_bar = k.get("progress_bar", None)

    ir = k.get("ir", None)

    # 保留分数从高到低的多少个
    top = k.get("top", 1)

    # 参数调整步长
    step = k.get("step", 1)

    # 每一次迭代最多保留多少参数
    max_len = k.get("max_len", 10)

    img = get_frame(i)   


    for n in range(0, 6):
        '''.....0...............................................'''
        if n == 0:
            for j in range(1, 255, step):

                ir.set_step_params(
                    hsv_range_limit={"lower": [j, 0, 0], "upper": [255, 255, 255]},
                )
                img_out = ir.run(img)
                info = ir.get_step_result("get_color_info", index=1)
                info2 = ir.get_step_result("get_color_info", index=2)


                hsv[(j, 0, 0, 255, 255, 255)] = 0

                if info == 1:
                    if info2 == 0: 
                        hsv[(j, 0, 0, 255, 255, 255)] += 1

                    else: hsv[(j, 0, 0, 255, 255, 255)] += 0.01

                    

        '''.....1...............................................'''
        if n == 1:

            for param in list(hsv.keys()):
                h = param[0]
                for j in range(1, 255, step):

                    ir.set_step_params(
                        hsv_range_limit={"lower": [h, j, 0], "upper": [255, 255, 255]},
                    )
                    img_out = ir.run(img)
                    info = ir.get_step_result("get_color_info", index=1)
                    info2 = ir.get_step_result("get_color_info", index=2)

                    hsv[(h, j, 0, 255, 255, 255)] = 0
                    
                    if info == 1:

                        if info2 == 0: 
                            hsv[(h, j, 0, 255, 255, 255)] += 1
                        else: hsv[(h, j, 0, 255, 255, 255)] += 0.01

        '''.....2...............................................'''
        if n == 2:
            for param in list(hsv.keys()):
                h, s = param[0], param[1] 
                for j in range(1, 255, step):  
                    

                    ir.set_step_params(
                        hsv_range_limit={"lower": [h, s, j], "upper": [255, 255, 255]},
                    )
                    img_out = ir.run(img)
                    info = ir.get_step_result("get_color_info", index=1)
                    info2 = ir.get_step_result("get_color_info", index=2)

                    hsv[(h, s, j, 255, 255, 255)] = 0

                    if info == 1:
                        
                        if info2 == 0: 
                            hsv[(h, s, j, 255, 255, 255)] += 1
                        else: hsv[(h, s, j, 255, 255, 255)] += 0.01


        '''.....3...............................................'''
        if n == 3:
            for param in list(hsv.keys()):
                h_min, s_min, v_min = param[0], param[1], param[2]
                for j in range(1, 255, step): 
                    ir.set_step_params(
                        hsv_range_limit={"lower": [h_min, s_min, v_min], "upper": [j, 255, 255]},
                    )
                    img_out = ir.run(img)
                    info = ir.get_step_result("get_color_info", index=1)
                    info2 = ir.get_step_result("get_color_info", index=2)

                    hsv[(h_min, s_min, v_min, j, 255, 255)] = 0

                    if info == 1:
                        if info2 == 0: hsv[(h_min, s_min, v_min, j, 255, 255)] += 1
                        else: hsv[(h_min, s_min, v_min, j, 255, 255)] += 0.01
        '''.....4...............................................'''

        if n == 4:
            for param in list(hsv.keys()):
                h_min, s_min, v_min = param[0], param[1], param[2]
                h_max = param[3]
                for j in range(1, 255, step): 

                    ir.set_step_params(
                        hsv_range_limit={"lower": [h_min, s_min, v_min], "upper": [h_max, j, 255]},
                    )
                    img_out = ir.run(img)
                    info = ir.get_step_result("get_color_info", index=1)
                    info2 = ir.get_step_result("get_color_info", index=2)

                    hsv[(h_min, s_min, v_min, h_max, j, 255)] = 0

                    if info == 1:
                        if info2 == 0: hsv[(h_min, s_min, v_min, h_max, j, 255)] += 1
                        else: hsv[(h_min, s_min, v_min, h_max, j, 255)] += 0.01
        '''.....5...............................................'''
        if n == 5:
            for param in list(hsv.keys()):
                h_min, s_min, v_min = param[0], param[1], param[2]
                h_max, s_max = param[3], param[4]
                for j in range(1, 255, step): 

                    ir.set_step_params(
                        hsv_range_limit={"lower": [h_min, s_min, v_min], "upper": [h_max, s_max, j]},
                    )
                    img_out = ir.run(img)
                    info = ir.get_step_result("get_color_info", index=1)
                    info2 = ir.get_step_result("get_color_info", index=2)

                    hsv[(h_min, s_min, v_min, h_max, s_max, j)] = 0
                    if info == 1:
                        if info2 == 0: hsv[(h_min, s_min, v_min, h_max, s_max, j)] += 1
                        else: hsv[(h_min, s_min, v_min, h_max, s_max, j)] += 0.01

        progress_bar.update(1)

        hsv = Get_param_one(hsv, max_len, top, mode = 'avg')
        
        for key, value in hsv.items():
            hsv_all2[key] = value 


    for key, value in hsv_all2.items():
            hsv_all[key] += value 


    # top_scores = sorted(score_dict_all.items(), key=lambda x: x[1], reverse=True)[:5]

    # for param, score in top_scores:
    #     print(f"2参数 {param} 的得分: {score}")



f_gb_all = defaultdict(float) 
f_gb_all2 = defaultdict(float) 
f_gb = {}

def f_gb_iteration(**k):
    global f_gb
    f_gb = {}

    # 表示当前帧的索引
    i = k.get("i", 0)

    ir = k.get("ir", None)

    step_x = k.get("step_x", 1)

    # 保留分数从高到低的多少个
    top = k.get("top", 1)

    # 每一次迭代最多保留多少参数
    max_len = k.get("max_len", 10)

    # 进度条
    progress_bar = k.get("progress_bar", None)

    img = get_frame(i)   

    for j in range(1, 8, 2):
        for i in range(0, 256, step_x):
            ir.set_step_params(
                filter_gaussianblur={"kernel": j, "sigmaX": i},
            )
            img_out = ir.run(img)

            info = ir.get_step_result("get_color_info", index=1)
            info2 = ir.get_step_result("get_color_info", index=2)

            f_gb[(j, i)] = 0
            
            if info == 1:
                if info2 == 0: 
                    f_gb[(j, i)] += 1
                else: f_gb[(j, i)] += 0.01


        progress_bar.update(1)

        f_gb = Get_param_one(f_gb, max_len, top, mode = 'avg')

        for key, value in f_gb.items():
            f_gb_all2[key] = value 


    for key, value in f_gb_all2.items():
        if key not in f_gb_all: f_gb_all[key] = 0
        f_gb_all[key] += value
        

    # for key, value in score_dict_f_gb_all.items():
    #     print(key, value)




f_br_all = defaultdict(float) 
f_br = {}



def f_br_iteration(**k):
    global f_br
    f_br = {}

    # 表示当前帧的索引
    i = k.get("i", 0)

    ir = k.get("ir", None)

    # 保留分数从高到低的多少个
    top = k.get("top", 1)

    # 每一次迭代最多保留多少参数
    max_len = k.get("max_len", 10)

    # 进度条
    progress_bar = k.get("progress_bar", None)

    img = get_frame(i)   



    for i in range(1, 50, 2):
        ir.set_step_params(
            filter_blur={"k": i},
        )
        img_out = ir.run(img)

        info = ir.get_step_result("get_color_info", index=1)
        info2 = ir.get_step_result("get_color_info", index=2)

        f_br[(i)] = 0
        
        if info == 1:
            if info2 == 0: 
                f_br[(i)] += 1
                # show.show_fps(img_out, 30)
                # print(i)
            else: f_br[(i)] += 0.01

        progress_bar.update(1)

    if len(f_br) > top:
        sorted_scores = sorted(f_br.items(), key=lambda x: x[1], reverse=True) 
        threshold = sorted_scores[top - 1][1]
        f_br = {k: v for k, v in f_br.items() if v >= threshold} 

    f_br = Get_param_one(f_br, max_len, top, mode = 'avg')

    for key, value in f_br.items():
        if key not in f_br_all: f_br_all[key] = 0
        f_br_all[key] += value



ir = img_run_cl()
it = img_trans
ic = img_cl

ir.register_cl([it.hsv_range_limit, it.filter_gaussianblur, it.filter_blur, ic.get_color_info])

ir.set_step_params(
    get_color_info = {"threshold": (5000), "x_limit": (500, 900), "y_limit": (100, 600)}, 
)


'''...需要改..........................'''
name += 'hsv_'
'''...需要改..........................'''
name_flag = find_start_p(name = name, dir_path = dir_path)
if name_flag != 0:
    print(f"{name}的训练已经完成")
else:
    name2 = name2.replace(name, '')

    # 有参数参考，并且 name2为文件名
    if name2 != 'None':
        name2 = name2.replace('None', '')
        name2 = sub_name(name2)
        file_path = os.path.join(dir_path, name2)
        with open(file_path, 'r') as f:
            '''...需要改..........................'''
            with tqdm(total=len(frames) * 10 * 6, desc=f"hsv-进度 {len(frames)}", ncols=100) as pbar:
                for idx, line in enumerate(f, start=1):
                    line = line.split('--')[0].strip()
                    use_param(name2, line)
                    for i in range(len(frames)):
                        hsv_iteration(ir=ir, i=i, progress_bar=pbar)
                    
                    top = Get_param_one(hsv_all, 1)
                    for param2, score in top.items():
                        all_param.append(f"{line.strip()}, {param2}--{score / len(frames) / idx * 100}%\n")
            '''...需要改..........................'''
    # 没有参数参考 
    else:
        '''...需要改..........................'''
        with tqdm(total=len(frames) * 6, desc=f"hsv-进度 {len(frames)}", ncols=100) as pbar:
            for i in range(len(frames)):
                hsv_iteration(ir=ir, i=i, progress_bar=pbar)

        top = Get_param_one(hsv_all, 10)
        # print(top)
        for param2, score in top.items():
            all_param.append(f"{param2}--{score / len(frames) * 100}%\n")
        '''...需要改..........................'''


    file_path = os.path.join(dir_path, name)
    with open(file_path, 'w') as f:
        f.write(''.join(all_param)) 
    
name2 += name
all_param.clear()






'''...需要改..........................'''
name += 'f_gb_'
'''...需要改..........................'''
name_flag = find_start_p(name = name, dir_path = dir_path)
if name_flag != 0:
    print(f"{name}的训练已经完成")
else:
    name2 = name2.replace(name, '')


    # 有参数参考，并且 name2为文件名
    if name2 != 'None':
        name2 = name2.replace('None', '')
        name2 = sub_name(name2)
        file_path = os.path.join(dir_path, name2)
        with open(file_path, 'r') as f:
            '''...需要改..........................'''
            with tqdm(total=len(frames) * 10 * 4, desc=f"f_gb-进度 {len(frames)}", ncols=100) as pbar:
                for idx, line in enumerate(f, start=1):
                    line = line.split('--')[0].strip()
                    use_param(name2, line)
                    for i in range(len(frames)):
                        f_gb_iteration(ir=ir, i=i, progress_bar=pbar)
                    
                    top = Get_param_one(f_gb_all, 1)
                    for param2, score in top.items():
                        
                        all_param.append(f"{line.strip()}, {param2}--{score / len(frames) / idx * 100}%\n")
            '''...需要改..........................'''
    # 没有参数参考 
    else:
        '''...需要改..........................'''
        with tqdm(total=len(frames) * 4, desc=f"f_gb-进度 {len(frames)}", ncols=100) as pbar:
            for i in range(len(frames)):
                f_gb_iteration(ir=ir, i=i, progress_bar=pbar)

        top = Get_param_one(f_gb_all, 10)

        for param2, score in top.items():
            all_param.append(f"{param2}--{score / len(frames) * 100}%\n")
        '''...需要改..........................'''


    file_path = os.path.join(dir_path, name)
    with open(file_path, 'w') as f:
        f.write(''.join(all_param)) 
    
name2 += name
all_param.clear()



'''...需要改..........................'''
name += 'f_br_'
'''...需要改..........................'''
name_flag = find_start_p(name = name, dir_path = dir_path)
if name_flag != 0:
    print(f"{name}的训练已经完成")
else:
    name2 = name2.replace(name, '')

    # 有参数参考，并且 name2为文件名
    if name2 != 'None':
        name2 = name2.replace('None', '')
        name2 = sub_name(name2)
        file_path = os.path.join(dir_path, name2)
        with open(file_path, 'r') as f:
            '''...需要改..........................'''
            with tqdm(total=len(frames) * 10 * 25, desc=f"f_br-进度 {len(frames)}", ncols=100) as pbar:
                for idx, line in enumerate(f, start=1):
                    line = line.split('--')[0].strip()
                    use_param(name2, line)
                    for i in range(len(frames)):
                        f_br_iteration(ir=ir, i=i, progress_bar=pbar)
                    
                    top = Get_param_one(f_br_all, 1)
                    for param2, score in top.items():
                        all_param.append(f"{line.strip()}, {param2}--{score / len(frames) / idx * 100}%\n")
            '''...需要改..........................'''
    # 没有参数参考 
    else:
        '''...需要改..........................'''
        with tqdm(total=len(frames) * 25, desc=f"f_br-进度 {len(frames)}", ncols=100) as pbar:
            for i in range(len(frames)):
                f_br_iteration(ir=ir, i=i, progress_bar=pbar)

        top = Get_param_one(f_br_all, 10)

        for param2, score in top.items():
            all_param.append(f"{param2}--{score / len(frames) * 100}%\n")
        '''...需要改..........................'''

    print(name)
    file_path = os.path.join(dir_path, name)
    with open(file_path, 'w') as f:
        f.write(''.join(all_param)) 
    
name2 += name
all_param.clear()






