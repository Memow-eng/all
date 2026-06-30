from app_path import share_mems
import numpy as np
from dataclasses import dataclass


@dataclass
class avoid_set_pos():
    def __init__(self):
        self.share_avoidpos = share_mems('avoid_pos')
        self.share_avoidpos.create(size = 24)
        
        self.share_setpos = share_mems('set_pos')
        self.share_setpos.create(size = 24)

        # self.share_nowpos = share_mems('now_pos')
        # self.share_nowpos.create(size = 24)


    def get_avoid_pos(self, pos):
        set_pos = self.share_setpos.read_data(24)
        set_pos = self.share_setpos.unpack_double_new(set_pos, 3)

        return pos - set_pos[:2]



    def set_pos(self, pos):
        pos = self.get_avoid_pos(pos)
        packed_data = self.share_avoidpos.pack_doubles_new(*pos)

        self.share_avoidpos.write_data(packed_data)


    def clear(self):
        data = [0, 0, 0]
        packed_data = self.share_avoidpos.pack_doubles_new(*data)
        self.share_avoidpos.write_data(packed_data)


