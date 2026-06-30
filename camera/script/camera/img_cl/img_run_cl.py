#!/usr/bin/env python3
# coding=utf-8


class img_run_cl:
    def __init__(self, callback=None):
        self.process_steps = []
        self.callback = callback 
        self.step_results = {} 
        self.step_params = {} 

    def register_cl(self, func_or_steps):
        if callable(func_or_steps):
            self.process_steps.append(func_or_steps)
        elif isinstance(func_or_steps, list):
            self.process_steps.extend(func_or_steps)
        elif isinstance(func_or_steps, dict):
            for step_name, step_func in func_or_steps.items():
                self.process_steps.append(step_func)

    def set_step_params(self, **params):
        for step_name, new_params in params.items():
            if step_name in self.step_params:
                self.step_params[step_name].update(new_params) 
            else:
                self.step_params[step_name] = new_params


    def get_step_result(self, step_name, index=0):
        results = self.step_results.get(step_name, None)
        
        if results is None: return None
        
        if not isinstance(results, tuple):  return results
        
        if len(results) > 1:    return results[index]
        return results[0] 


    def run(self, image):
        for step in self.process_steps:
            if self.callback:   
                self.callback(image, step) 

            step_params = self.step_params.get(step.__name__, {}) 

            results = step(img=image, **step_params)

            self.step_results[step.__name__] = results

            image = results[0] if isinstance(results, tuple) else results
        return image
