#!/usr/bin/env python3
# coding=utf-8

import os
import subprocess
import re
from multiprocessing import Process
import shutil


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
        content_2 += f"       hsv_range_limit = {a1}\"lower\": {ranges[0]}{c2}, \"upper\": {c1}{ranges[1]}{a2}{b}{d}"
    elif lower_name == 'to_gray':
        content_1 += f"{it_}to_gray{b}"
    elif lower_name == 'to_canny':
        ranges = values.split(', ')
        content_1 += f"{it_}to_canny{b}"
        content_2 += f"       to_canny = {a1}\"min\": {ranges[0]}, \"max\": {ranges[1]}{a2}{b}{d}"
    elif lower_name == 'edge_area':
        ranges = values.split('), (')
        print(f"ranges: {ranges}")
        content_1 += f"{ic_}get_edge_info{b}"
        content_2 += (f"       get_edge_info = {a1}\"area\": {ranges[0]}{c2}, \"edge_count\": {c1}{ranges[1]}{c2}, "
                      f"\"accuracy\": {c1}{ranges[2]}{c2}, \"x_limit\": {c1}{ranges[3]}{c2}, "
                      f"\"y_limit\": {c1}{ranges[4]}{a2}{b}{d}")

    
    elif lower_name == 'qr_area':
        content_1 += f"{ic_}get_qr_info{b}"


    elif lower_name == 'pixel_area':
        ranges = values.split('), (')
        content_1 += f"{ic_}get_color_info{b}"
        content_2 += f"       get_color_info = {a1}\"threshold\": {ranges[0]}{c2}, \"x_limit\": {c1}{ranges[1]}{c2}, \"y_limit\": {c1}{ranges[2]}{a2}{b}{d}"
    elif lower_name == 'f_gb':
        ranges = values.split(', ')
        content_1 += f"{it_}filter_gaussianblur{b}"
        content_2 += f"       filter_gaussianblur = {a1}\"kernel\": {ranges[0]}, \"sigmaX\": {ranges[1]}{a2}{b}{d}"
    elif lower_name == 'f_br':
        content_1 += f"{it_}filter_blur{b}"
        content_2 += f"       filter_blur = {a1}\"k\": {values}{a2}{b}{d}"
    elif lower_name == 'f_mb':
        content_1 += f"{it_}filter_medianblur{b}"
        content_2 += f"       filter_medianblur = {a1}\"k\": {values}{a2}{b}{d}"
    elif lower_name == 'f_btr':
        ranges = values.split(', ')
        content_1 += f"{it_}filter_bilateral{b}"
        content_2 += f"       filter_bilateral = {a1}\"d\": {ranges[0]}, \"sigmaColor\": {ranges[1]}, \"sigmaSpace\": {ranges[2]}{a2}{b}{d}"
    elif lower_name == 'f_bx':
        content_1 += f"{it_}filter_box{b}"
        content_2 += f"       filter_box = {a1}\"ksize\": {values}{a2}{b}{d}"
    elif lower_name == 'ct_ch':
        ranges = values.split(', ')
        content_1 += f"{it_}contrast_clahe{b}"
        content_2 += f"       contrast_clahe = {a1}\"clipLimit\": {ranges[0]}, \"tileGridSize\": {ranges[1]}{a2}{b}{d}"
    elif lower_name == 'm_dl':
        content_1 += f"{it_}mor_dilate{b}"
        content_2 += f"       mor_dilate = {a1}\"kernel\": {values}{a2}{b}{d}"
    elif lower_name == 'm_ed':
        content_1 += f"{it_}mor_erode{b}"
        content_2 += f"       mor_erode = {a1}\"kernel\": {values}{a2}{b}{d}"
    elif lower_name == 'm_op':
        content_1 += f"{it_}mor_open{b}"
        content_2 += f"       mor_open = {a1}\"kernel\": {values}{a2}{b}{d}"
    elif lower_name == 'm_cs':
        content_1 += f"{it_}mor_close{b}"
        content_2 += f"       mor_close = {a1}\"kernel\": {values}{a2}{b}{d}"
    elif lower_name == 'm_gd':
        content_1 += f"{it_}mor_gradient{b}"
        content_2 += f"       mor_gradient = {a1}\"kernel\": {values}{a2}{b}{d}"
    elif lower_name == 'm_th':
        content_1 += f"{it_}mor_tophat{b}"
        content_2 += f"       mor_tophat = {a1}\"kernel\": {values}{a2}{b}{d}"
    elif lower_name == 'm_bh':
        content_1 += f"{it_}mor_blackhat{b}"
        content_2 += f"       mor_blackhat = {a1}\"kernel\": {values}{a2}{b}{d}"
    elif lower_name == 'm_thg':
        content_1 += f"{it_}mor_thinning{b}"
    elif lower_name == 'chel':
        content_1 += f"{it_}contrast_hist_equalization{b}"

    return content_1, content_2


'''....处理 out 部分，将方法字符串转换为相关代码..............................................................'''
def process_out_method(name, values, get_img_data, other1, intermediate, file_contents):
    d = '\n'
    if name.lower() == 'c_pos':
        get_img_data += '        info1 = ir.get_step_result("get_edge_info", index = 1)' + d
        intermediate += (d + file_contents['c_pos'] + d +
                         f"                {values}_out_data = {values}_share.pack_floats(center_x, center_y)" + d +
                         f"                {values}_share.write_data({values}_out_data)" + d)
        other1 += (f'{values}_share = share_mems("{values}")' + d +
                   f'{values}_share.unlink()' + d +
                   f'{values}_share.create(size = 64)' + d + d)
        
    elif name.lower() == 'bool':
        get_img_data += f'        {values}_info = ir.get_step_result("get_color_info", index = 1)  ' + d
        other1 += (f'{values}_share = share_mems("{values}")' + d +
                   f'{values}_share.unlink()' + d +
                   f'{values}_share.create(size = 32)' + d + d)
        intermediate += (f"        {values}_info_bytes = {values}_share.int_trans_b({values}_info)" + d +
                         f"        {values}_share.write_data({values}_info_bytes)" + d)


    elif name.lower() == 'qr_cpos':
        get_img_data += (
            '        img2 = img.copy()' + d +
            '        info1 = ir.get_step_result("get_edge_info", index=1)' + d +
            '        ranges, _ = info1' + d +
            '        ir.set_step_params(get_qr_info = {"ranges":ranges, "img_start": img2})' + d +
            '        info = ir.get_step_result("get_qr_info", index=1)' + d
        )

        intermediate += (d + file_contents['c_pos'] + d +
                         f"                {values}_out_datacpos = {values}_share.pack_floats(center_x, center_y)" + d +
                         f"                {values}_out_dataqr = {values}_share.pack_strings(info)" + d +
                         f"                {values}_out_data = {values}_out_datacpos + {values}_out_dataqr" + d +
                         f"                {values}_share.write_data({values}_out_data)" + d)
        other1 += (f'{values}_share = share_mems("{values}")' + d +
                   f'{values}_share.unlink()' + d +
                   f'{values}_share.create(size = 64)' + d + d)       
           
    elif name.lower() == 'color':


        intermediate += ('        info1 = ir.get_step_result("get_edge_info", index = 1)' + d+
                         '        if info1:' + d +
                        f"            {values}_info = '{values}'" + d +
                        f"            {values}_color_bytes = {values}_is_out_color_share.pack_strings({values}_info)" + d +
                        f"            {values}_is_out_color_share.write_data({values}_color_bytes)" + d +
                        '        else:' + d +
                        f"            {values}_color_bytes = {values}_is_out_color_share.pack_strings('none')" + d +
                        f'            {values}_is_out_color_share.write_data({values}_color_bytes) ' + d
        )
        
        other1 += (
            f'{values}_is_out_color_share = share_mems("{values}_data")' + d +
            f'{values}_is_out_color_share.unlink()' + d +
            f'{values}_is_out_color_share.create(size = 32)' + d + d
        )



    return get_img_data, other1, intermediate



'''....处理 is_out_image 部分，生成输出图片相关代码..............................................................'''
def process_is_out_image(name, values, other2, while_c_1, file_key):
    d = '\n'
    if name == 'True':
        other2 += (f'{file_key}_is_out_image_share = share_mems("{values}")' + d +
                   f'{file_key}_is_out_image_share.unlink()' + d +
                   f'{file_key}_is_out_image_share.create(size = img_w * img_h * 3)' + d + d)
        while_c_1 += ('        if info1:' + d +
                      f'            {file_key}_img_copy = img.copy()' + d +
                      f'            {file_key}_draw_img = show.draw_edge({file_key}_img_copy, info1)' + d +
                      f'            {file_key}_is_out_image_share.write_data({file_key}_draw_img.tobytes()) ' + d +
                      '        else:' + d +
                      f'            {file_key}_is_out_image_share.write_data(img_pro.tobytes()) ' + d + d)
    elif name == 'NoWhile_c_1':

        other2 += (f'{file_key}_is_out_image_share = share_mems("{values}")' + d +
            f'{file_key}_is_out_image_share.unlink()' + d +
            f'{file_key}_is_out_image_share.create(size = img_w * img_h * 3)' + d + d)

        pass


    return other2, while_c_1


if __name__ == "__main__":
    # 定位目录路径
    current_dir = os.path.dirname(os.path.abspath(__file__))
    dir_path = os.path.abspath(os.path.join(current_dir, '../../../image_coder/image_coder'))
    output_dir = os.path.join(current_dir, '__temp__/f_temp')
    template_path = os.path.join(current_dir, '__template__')
    os.makedirs(output_dir, exist_ok=True)

    # 提取数据和模板
    keys = ['base_method', 'out', 'time', 'is_out_image', 'out_image', 'type']
    data_dict = read_data_files(dir_path, keys)
    file_contents = read_templates(template_path)

    # 一些常量和初始字符串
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
        other1 = ''
        intermediate = ''
        for name, values in matches_out:
            get_img_data, other1, intermediate = process_out_method(name, values, get_img_data, other1, intermediate, file_contents)

        # 处理 is_out_image 部分
        key_is_out_image = f"{file_key}_is_out_image"
        methods_str_is_out_image = data_dict.get(key_is_out_image, [""])[0]
        matches_is_out_image = re.findall(pattern, methods_str_is_out_image)
        other2 = ''
        while_c_1 = ''
        for name, values in matches_is_out_image:
            other2, while_c_1 = process_is_out_image(name, values, other2, while_c_1, file_key)

        '''
            other: 进程与start代码之间的部分

            content_all1：线程初始化部分，注册方法

            content_all2：线程初始化部分，参数写入

            get_img_data：循环部分，读取图像

            while_c_1：数据发送部分。发送图像

            intermediate：数据发生部分。发生其他数据比如中心坐标，是否识别到
        '''
        content = (file_contents.get('start', '') + d +
                   other1 + d +
                   other2 + d +
                   file_contents.get('img_cl_work', '') + d +
                   content_all1 + d + d +
                   content_all2 + d +
                   get_img_data + d +
                   while_c_1 + d +
                   intermediate + d +
                   file_contents.get('main_no_out', '') + d)


        with open(output_file_path, 'w', encoding='utf-8') as py_file:
            py_file.write(content)
        os.chmod(output_file_path, 0o755)

        processes.append([file_key, output_file_path, data_dict])

        


run_multiple_processes(processes)
# try:
#     run_multiple_processes(processes)
# except OSError as e:
#     print(f"发生错误：{e}")
#     if os.path.exists(output_dir):
#         shutil.rmtree(output_dir)
# finally:
#     if os.path.exists(output_dir):
#         shutil.rmtree(output_dir)