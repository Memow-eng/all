#!/bin/bash

SCRIPT_DIR=$(dirname "$0")
PYTHON_DIR=$(dirname "$SCRIPT_DIR")/script/__temp__/py_temp


for file in "$PYTHON_DIR"/*.py; do
    if [[ -f "$file" ]]; then
        mv "$file" "${file%.py}.pyx"
        echo "已将 $file 后缀改为 .pyx"
    fi
done

for pyx_file in "$PYTHON_DIR"/*.pyx; do
    if [[ -f "$pyx_file" ]]; then
        echo "正在编译 $pyx_file 为 C 文件 ..."

        cython --embed -o "${pyx_file%.pyx}.c" "$pyx_file"
        echo "已生成 C 文件：${pyx_file%.pyx}.c"
    fi
done

for c_file in "$PYTHON_DIR"/*.c; do
    if [[ -f "$c_file" ]]; then
        echo "正在使用 gcc 编译 C 文件：$c_file ..."

        gcc "$c_file" -o "${c_file%.c}" -I/usr/include/python3.6 -lpython3.6m

        if [[ -f "${c_file%.c}" ]]; then
            echo "编译成功，生成的二进制文件：${c_file%.c}"

            echo "正在运行二进制文件 ${c_file%.c} ..."
            ./"${c_file%.c}"
        else
            echo "编译失败：${c_file%.c}"
        fi
    fi
done
