#include <algorithm>
#include <iostream>
#include "base/sys/define/define.hpp"



class pid 
{
    public:
        pid(f64 p = 0.0, f64 i = 0.0, f64 d = 0.0, f64 in_range_min = 0.0, f64 in_range_max = 0.0, 
            f64 out_range_min = 0.0, f64 out_range_max = 0.0): 
            _p(p), _i(i), _d(d), in_range_min(in_range_min), in_range_max(in_range_max), 
            out_range_min(out_range_min), out_range_max(out_range_max), 
            _previous_error(0.0), _previous_delta_error(0.0), _previous_output(0.0), _integral(0.0) {}

        f64 get_output_pos(f64 error) 
        {
            f64 error_later_clipped = std::max(in_range_min, std::min(error, in_range_max));

            f64 error_later_mapped = out_range_min + (out_range_max - out_range_min) / (in_range_max - in_range_min) * (error_later_clipped - in_range_min);

            _integral += error_later_mapped;
            _integral = std::max(out_range_min, std::min(_integral, out_range_max));

            f64 derivative = error_later_mapped - _previous_error;
            f64 output = _p * error_later_mapped + _d * derivative + _i * _integral;

            _previous_error = error_later_mapped;
            return output;
        }

        void reset(f64 kp, f64 ki, f64 kd) 
        {
            _p = kp;
            _i = ki;
            _d = kd;
        }

        void get_pid(f64 &kp, f64 &ki, f64 &kd) const 
        {
            kp = _p;
            ki = _i;
            kd = _d;
        }

        void set_out_range(f64 out_min, f64 out_max) 
        {
            out_range_min = out_min;
            out_range_max = out_max;
        }

    private:
        f64 _p, _i, _d;
        f64 _previous_error, _previous_delta_error, _previous_output;
        f64 in_range_min, in_range_max;
        f64 out_range_min, out_range_max;
        f64 _integral;
};



