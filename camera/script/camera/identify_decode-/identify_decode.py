from pyzbar.pyzbar import decode

class identify_decode:
    def __init__ (self, **k):
        self.mode = k.get("mode")
        self.callback = k.get("callback", None)

    def identify(self, **k):
        img = k.get("img")
        ranges = k.get("range", None)
        
        result_data = []
        
        if self.mode == "normal":
            if ranges is not None:
                for r in ranges: 
                    x_min, y_min, x_max, y_max = r
                    cropped_img = img[y_min:y_max, x_min:x_max] 

                    if cropped_img.size == 0: continue
                    
                    decoded_data = decode(cropped_img)
                    for data in decoded_data:
                        result_data.append(data.data.decode('utf-8'))  
            else:
                decoded_data = decode(img)
        
        if self.callback:
            self.callback(result_data)
        
        return img, result_data
