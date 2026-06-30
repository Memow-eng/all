#!/usr/bin/env python3
# coding=utf-8


from .mode import get_image_base



class image_getter:
    def __init__(self, strategy):
        if not isinstance(strategy, get_image_base):
            raise TypeError("图像获取策略选择错误")
        self._strategy = strategy

    def get_image(self, **kwargs):
        img = self._strategy.get_image(**kwargs)
        return img
    
    def reset_video(self):
        self._strategy.reset_video()