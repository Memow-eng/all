#pragma once

#include <chrono>
#include <unordered_map>
#include <string>
#include <thread>

using TimePoint = std::chrono::steady_clock::time_point;
static std::unordered_map<std::string, TimePoint> task_times;


#define RunTick() std::this_thread::sleep_for(std::chrono::milliseconds(1));  

#define UPDATE_TICK(task_name) \
    task_times[task_name] = std::chrono::steady_clock::now(); 

// return u8 is false
#define RunTask(task_name, task_fun, fre)  \
do {                                                \
    if (task_times.find(task_name) == task_times.end())  task_times[task_name] = std::chrono::steady_clock::now(); \
    auto now = std::chrono::steady_clock::now();            \
    double elapsed = std::chrono::duration<double>(now - task_times[task_name]).count(); \
    if (elapsed > (1.0 / fre)) {                          \
        task_fun;                                  \
        UPDATE_TICK(task_name);                                 \
    }                                                           \
} while (0)


static int hasRun[8]; 

#define RUN_ONCE(num, statement) if(!hasRun[num]) {hasRun[num] = 1; statement;  };

#define RESET(num) {hasRun[num] = 0;};

#define CHECK(num) (hasRun[num])