#!/usr/bin/env python3
# coding=utf-8

import os
import subprocess
import re
from multiprocessing import Process
import shutil

current_dir = os.path.dirname(os.path.abspath(__file__))

# 文档读取位置
dir_path = os.path.abspath(os.path.join(current_dir, '__temp__/p_temp'))

# 运行文件输出位置
output_dir = os.path.join(current_dir, '__temp__/py_temp')

# 模板读取位置
template_path = os.path.join(current_dir, '__template__')

# 训练  模板读取位置
trian_template_path = os.path.join(current_dir, '__template__/train_temp')



all_p = os.path.abspath(os.path.join(current_dir, '../../../image_coder/train/start_p'))

os.makedirs(output_dir, exist_ok=True)
os.makedirs(all_p, exist_ok=True)

'''......读取文件内容，保存参数....................................................'''
def read_data_files(dir_path, keys):
    data = {}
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
                    matched = False
                    for key in keys:
                        prefix = f"{key}:"
                        if line.startswith(prefix):
                            current_key = f"{file_key}_{key}"
                            value = line.split(':', 1)[1].strip()
                            data.setdefault(current_key, []).append(value)
                            matched = True
                            break
                    if not matched and current_key:
                        data[current_key][-1] += f" {line}"
        except Exception as e:
            print(f"读取文件 {file_path} 时出错: {e}")
    return data



'''....读取模板文件...................................................'''
def read_templates(template_path):
    templates = {}
    for file_name in os.listdir(template_path):
        file_path = os.path.join(template_path, file_name)
        if os.path.isfile(file_path):
            with open(file_path, 'r', encoding='utf-8') as f:
                templates[file_name] = f.read()
    return templates



'''....运行文件...................................................'''
def run_process(file_key, file_path, data_dict):
    try:
        # 启动条件
        if data_dict[f'{file_key}_time'][0] == "immediately":
            process = subprocess.Popen(['python3', file_path])
            try:
                process.wait()
            except KeyboardInterrupt:
                process.terminate() 
                process.wait() 
        else:
            pass 
    except Exception as e:
        print(f"Error: {file_key}: {e}")

def run_multiple_processes(processes):
    process_objects = []
    for process_info in processes:
        file_key, file_path, data_dict = process_info
        p = Process(target=run_process, args=(file_key, file_path, data_dict))
        p.start()
        process_objects.append(p)

    try:
        for p in process_objects:
            p.join()
    except KeyboardInterrupt:
        for p in process_objects:
            p.terminate()
        for p in process_objects:
            p.join()


'''....处理 base_method 部分，将每种方法的字符串转换为对应的 content 代码.................................................................'''
'''....添加文件处理方法.................................................................'''
def process_base_method(name, values, content_vars, constants):
    content_1, content_2 = content_vars
    it_, ic_, b, d, a1, a2, c2, c1 = constants
    lower_name = name.lower()
    if lower_name == 'hsv':
        ranges = values.split('), (')
        content_1 += f"{it_}hsv_range_limit{b}"
    elif lower_name == 'to_gray':
        content_1 += f"{it_}to_gray{b}"
    elif lower_name == 'to_canny':
        ranges = values.split(', ')
        content_1 += f"{it_}to_canny{b}"
    elif lower_name == 'edge_area':
        ranges = values.split('), (')
        print(f"ranges: {ranges}")  # 打印 ranges 的值
        content_1 += f"{ic_}get_edge_info{b}"
        content_2 += (f"       get_edge_info = {a1}\"area\": {ranges[0]}{c2}, \"edge_count\": {c1}{ranges[1]}{c2}, "
                      f"\"accuracy\": {c1}{ranges[2]}{c2}, \"x_limit\": {c1}{ranges[3]}{c2}, "
                      f"\"y_limit\": {c1}{ranges[4]}{a2}{b}{d}")
        
    elif lower_name == 'pixel_area':
        
        ranges = values.split('), (')
        content_1 += f"{ic_}get_color_info{b}"
        content_2 += f"       get_color_info = {a1}\"threshold\": {ranges[0]}{c2}, \"x_limit\": {c1}{ranges[1]}{c2}, \"y_limit\": {c1}{ranges[2]}{a2}{b}{d}"
    
    elif lower_name == 'qr_area':
        content_1 += f"{ic_}get_qr_info{b}"
    
    elif lower_name == 'f_gb':
        ranges = values.split(', ')
        content_1 += f"{it_}filter_gaussianblur{b}"
    elif lower_name == 'f_br':
        content_1 += f"{it_}filter_blur{b}"
    elif lower_name == 'f_mb':
        content_1 += f"{it_}filter_medianblur{b}"
    elif lower_name == 'f_btr':
        ranges = values.split(', ')
        content_1 += f"{it_}filter_bilateral{b}"
    elif lower_name == 'f_bx':
        content_1 += f"{it_}filter_box{b}"
    elif lower_name == 'ct_ch':
        ranges = values.split(', ')
        content_1 += f"{it_}contrast_clahe{b}"
    elif lower_name == 'm_dl':
        content_1 += f"{it_}mor_dilate{b}"
    elif lower_name == 'm_ed':
        content_1 += f"{it_}mor_erode{b}"
    elif lower_name == 'm_op':
        content_1 += f"{it_}mor_open{b}"
    elif lower_name == 'm_cs':
        content_1 += f"{it_}mor_close{b}"
    elif lower_name == 'm_gd':
        content_1 += f"{it_}mor_gradient{b}"
    elif lower_name == 'm_th':
        content_1 += f"{it_}mor_tophat{b}"
    elif lower_name == 'm_bh':
        content_1 += f"{it_}mor_blackhat{b}"
    elif lower_name == 'm_thg':
        content_1 += f"{it_}mor_thinning{b}"
    return content_1, content_2



'''....训练方法添加.................................................................'''
def get_trian_temp(other, name, file_contents):
    lower_name = name.lower()
    if lower_name == 'hsv':
        other += file_contents.get('hsv_iteration', '')
    elif lower_name == 'f_br':
        other += file_contents.get('f_br_iteration', '')
    elif lower_name == 'f_gb':
        other += file_contents.get('f_gb_iteration', '')
    elif lower_name == 'to_canny':
        other += file_contents.get('to_canny_iteration', '')
    elif lower_name == 'f_mb':
        other += file_contents.get('filter_medianblur_iteration', '')
    elif lower_name == 'f_btr':
        other += file_contents.get('filter_bilateral_iteration', '')
    elif lower_name == 'f_bx':
        other += file_contents.get('filter_box_iteration', '')
    elif lower_name == 'ct_ch':
        other += file_contents.get('contrast_clahe_iteration', '')
    elif lower_name == 'm_dl':
        other += file_contents.get('mor_dilate_iteration', '')
    elif lower_name == 'm_ed':
        other += file_contents.get('mor_erode_iteration', '')
    elif lower_name == 'm_op':
        other += file_contents.get('mor_open_iteration', '')
    elif lower_name == 'm_cs':
        other += file_contents.get('mor_close_iteration', '')
    elif lower_name == 'm_gd':
        other += file_contents.get('mor_gradient_iteration', '')
    elif lower_name == 'm_th':
        other += file_contents.get('mor_tophat_iteration', '')
    elif lower_name == 'm_bh':
        other += file_contents.get('mor_blackhat_iteration', '')




    return other


'''....运行方法添加.................................................................'''
def run_trian(trian, name, file_contents):
    lower_name = name.lower()

    if lower_name == 'hsv':
        trian += file_contents.get('hsv_train', '')
        trian += file_contents.get('edge_train', '')


    elif lower_name == 'f_gb':
        trian += file_contents.get('f_gb_train', '')
    elif lower_name == 'f_br':
        trian += file_contents.get('f_br_train', '')
    elif lower_name == 'to_canny':
        trian += file_contents.get('to_canny_train', '')
        trian += file_contents.get('edge_train', '')

    elif lower_name == 'f_mb':
        trian += file_contents.get('filter_medianblur_train', '')

    elif lower_name == 'f_btr':
        trian += file_contents.get('filter_bilateral_train', '')

    elif lower_name == 'f_bx':
        trian += file_contents.get('filter_box_train', '')
    elif lower_name == 'ct_ch':
        trian += file_contents.get('contrast_clahe_train', '')
    elif lower_name == 'm_dl':
        trian += file_contents.get('mor_dilate_train', '')
    elif lower_name == 'm_ed':
        trian += file_contents.get('mor_erode_train', '')
    elif lower_name == 'm_op':
        trian += file_contents.get('mor_open_train', '')
    elif lower_name == 'm_cs':
        trian += file_contents.get('mor_close_train', '')
    elif lower_name == 'm_gd':
        trian += file_contents.get('mor_gradient_train', '')
    elif lower_name == 'm_th':
        trian += file_contents.get('mor_tophat_train', '')
    elif lower_name == 'm_bh':
        trian += file_contents.get('mor_blackhat_train', '')





    return trian


'''....模式................................................................'''
c_e_data = 'the_mode = "color_rcg, edge_rcg"'
c = 'the_mode = "color_rcg"'
e = 'the_mode = "edge_rcg"'
qr_numberlimit = 'the_mode = "qr_rcg_numberlimit"'

def get_mode(mode_t, matches, trian_data):
    num = 0b00000000

    for name, values in matches:
        lower_name = name.lower()
        
        if lower_name == 'hsv':
            num |= 0b1 
        elif lower_name == 'edge_area':
            num |= 0b10 
        elif lower_name == 'pixel_area':
            num |= 0b100  



    if num == 0b00000011:  
        mode_t = c_e_data
        trian_data += file_contents.get('edge_train', '') 
    elif num == 0b00000101: 
        mode_t = c
    elif num == 0b00000010:  
        mode_t = e
        trian_data += file_contents.get('edge_train', '') 
    elif num == 0b00000011:
        mode_t = qr_numberlimit
        trian_data += file_contents.get('edge_train', '')
    
    else:
        mode_t = 'the_mode = "unknown"'

    
    return mode_t, trian_data



    

if __name__ == "__main__":
    # 提取数据和模板
    keys = ['base_method', 'out', 'time', 'is_out_image', 'out_image', 'type']
    data_dict = read_data_files(dir_path, keys)
    file_contents = read_templates(template_path)

    '''......................一些常量和初始字符串..........................'''
    d = '\n'
    it_ = 'it.'
    ic_ = 'ic.'
    b = ', '
    a1 = '{'
    a2 = '}'
    c1 = '('
    c2 = ')'

    content_start1 = '    ir.register_cl(['
    content_end1 = '])'
    content_start2 = '    ir.set_step_params('
    content_end2 = '    \n    )'

    processes = []

    pattern = r'(\w+)\[(.*?)\]'

    '''......................一些常量和初始字符串..........................'''

    # 遍历所有源文件，生成对应输出文件并添加进程任务
    for file_name in os.listdir(dir_path):
        file_key = file_name.replace('-', '_').replace('.', '_')
        output_file_path = os.path.join(output_dir, f"{file_name}.py")

        # 处理 base_method
        key_base_method = f"{file_key}_base_method"
        methods_str = data_dict.get(key_base_method, [""])[0]
        matches = re.findall(pattern, methods_str)
        content_1 = ''
        content_2 = '\n'
        constants = (it_, ic_, b, d, a1, a2, c2, c1)
        for name, values in matches:
            content_1, content_2 = process_base_method(name, values, (content_1, content_2), constants)
        content_all1 = content_start1 + content_1 + content_end1
        content_all2 = content_start2 + content_2 + content_end2

        # 处理 out 部分
        key_out = f"{file_key}_out"
        methods_str_out = data_dict.get(key_out, [""])[0]
        matches_out = re.findall(pattern, methods_str_out)
        get_img_data = file_contents.get('get_img', '')


        # for name, values in matches_out:
        #     get_img_data, other1, intermediate = process_out_method(name, values, get_img_data, other1, intermediate, file_contents)

        # 处理 is_out_image 部分
        key_is_out_image = f"{file_key}_is_out_image"
        methods_str_is_out_image = data_dict.get(key_is_out_image, [""])[0]
        matches_is_out_image = re.findall(pattern, methods_str_is_out_image)
        # for name, values in matches_is_out_image:
        #     other2, while_c_1 = process_is_out_image(name, values, other2, while_c_1, file_key)

        mode_t = ''
        trian_data = ''


        other = file_contents.get('edge_iterantion', '')
        for name, values in matches:
            other = get_trian_temp(other, name, file_contents)

        for name, values in matches:
            trian_data = run_trian(trian_data, name, file_contents)

        
        mode_t, trian_data = get_mode(mode_t, matches, trian_data)
        '''
            other: 进程与start代码之间的部分。。。。需要

            content_all1：线程初始化部分，注册方法。。。。需要

            content_all2：线程初始化部分，参数写入。。。。需要

            trian_data：img_cl_work内部的逻辑
        '''
        # 拼接最终内容
        content = (file_contents.get('train_start', '') + d +
                   mode_t + d +
                   other + d +
                #    other2 + d +
                   file_contents.get('train_cl_work', '') + d +
                   content_all1 + d + d +
                   content_all2 + d +
                    trian_data + d +
                #    get_img_data + d +
                #    while_c_1 + d +
                #    intermediate + d +
                   file_contents.get('main_no_out', '') + d
                   )


        with open(output_file_path, 'w', encoding='utf-8') as py_file:
            py_file.write(content)
        os.chmod(output_file_path, 0o755)

        processes.append([file_key, output_file_path, data_dict])


# run_multiple_processes(processes)   

try:
    run_multiple_processes(processes)
except OSError as e:
    print(f"发生错误：{e}")
    if os.path.exists(output_dir):
        shutil.rmtree(output_dir)
finally:
    if os.path.exists(output_dir):
        shutil.rmtree(output_dir)
        shutil.rmtree(dir_path)









# use_param(name2, line)


data_list = []

for file_name2 in os.listdir(all_p):
    file_path = os.path.join(all_p, file_name2)

    if not os.path.isfile(file_path):
        continue

    with open(file_path, 'r', encoding='utf-8') as file:
        for line in file:
            parts = line.split('--')
            if len(parts) > 1:
                param = parts[0].strip()
                data = parts[1].strip()

                try:
                    score = float(data.replace('%', ''))
                    data_list.append((file_name2, param, score)) 
                except ValueError:
                    continue  


data_list.sort(key=lambda x: x[2], reverse=True)


max_score = data_list[0][2] if data_list else None



run_fil_data = f'''
time: 

base_method: 

out: 

is_out_image: 

#
#
## 将4个参数填入,参考 demo
#
#
## 下面为参数

'''



if max_score is not None:
    for file_name, param, score in data_list:
        if score == max_score:
            run_fil_data += "#" + f"参数顺序: {file_name}, 参数: {param}, 概率: {score}%" + "\n"
  

import random
import string

run_fil = os.path.abspath(os.path.join(current_dir, '../../../image_coder/all_work'))

os.makedirs(run_fil, exist_ok=True)  


random_filename = ''.join(random.choices(string.ascii_letters + string.digits, k=10))


file_path = os.path.join(run_fil, random_filename)


with open(file_path, "w") as f:
    f.write(run_fil_data)