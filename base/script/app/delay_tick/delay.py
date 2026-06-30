#!/usr/bin/env python3
# coding=utf-8

import time

class DelayTick:
    def __init__(self):
        self.last_time = time.time()

    def delay_tick(self, s):
        self.current_time = time.time()
        if self.current_time - self.last_time >= s: return 1
        return 0
    
    def reset(self):
        self.last_time = self.current_time



