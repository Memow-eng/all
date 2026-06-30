import cv2
import numpy as np
from pyzbar.pyzbar import decode


# 输入值一定要有img，同时返回值的第一个为img（可返回多个不同数据）
class img_cl:
    # 提取轮廓 + 面积限制 + 边数限制
    # 返回值：图像 + 提取轮廓 并 范围限制 并 边数限制 的图像左上角与右下角坐标 + 对应边数
    def get_edge_info(img, **k):
        # 获取参数
        area = k.get("area", [0, 1e7])
        min_area = area[0]
        max_area = area[1]

        edge_count = k.get("edge_count", [0, 1e7])
        min_edge_count = edge_count[0]
        max_edge_count = edge_count[1]

        accuracy = k.get("accuracy", 0.02)


        x_limit = k.get("x_limit", [-1e7, 1e7])
        y_limit = k.get("y_limit", [-1e7, 1e7])

        x_min_limit = x_limit[0]
        x_max_limit = x_limit[1]

        y_min_limit = y_limit[0]
        y_max_limit = y_limit[1]



        contours, _ = cv2.findContours(img, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)[-2:]

        ranges = []
        edge_counts = [] 

        for cnt in contours:
            area = cv2.contourArea(cnt)
            if min_area <= area <= max_area:
                peri = cv2.arcLength(cnt, True)
                approx = cv2.approxPolyDP(cnt, accuracy * peri, True)

                if min_edge_count <= len(approx) <= max_edge_count:
                    x_min = min(approx[:, 0, 0])
                    x_max = max(approx[:, 0, 0])
                    y_min = min(approx[:, 0, 1])
                    y_max = max(approx[:, 0, 1])

                    if (x_min >= x_min_limit and x_max <= x_max_limit and
                        y_min >= y_min_limit and y_max <= y_max_limit):
                        ranges.append([x_min, y_min, x_max, y_max])
                        edge_counts.append(len(approx))

        return img, (ranges, edge_counts)
    

    def get_color_info(img, **k):
        y_limit = k.get("y_limit", (0, img.shape[0]))
        x_limit = k.get("x_limit", (0, img.shape[1]))
        threshold = k.get("threshold", 5000)

        bool_mask = 0  
        bool_outside_mask = 0  

        mask_region = img[y_limit[0]:y_limit[1], x_limit[0]:x_limit[1]]

        outside_region = img.copy()
        outside_region[y_limit[0]:y_limit[1], x_limit[0]:x_limit[1]] = 0

        non_zero_area = np.count_nonzero(mask_region == 255)

        non_zero_outside = np.count_nonzero(outside_region == 255)

        if non_zero_area > threshold:   bool_mask = 1

        if non_zero_outside > 0: bool_outside_mask = 1

        return img, bool_mask, bool_outside_mask
    def get_qr_info(img, **k):
        ranges = k.get("ranges", None)
        img_start = k.get("img_start", None)
        
        result_data = []
        if ranges is not None:
            for r in ranges:
                x_min, y_min, x_max, y_max = r
                cropped_img = img_start[y_min:y_max, x_min:x_max] 
                if cropped_img.size == 0: continue
                decoded_data = decode(cropped_img)

                for data in decoded_data:
                    result_data.append(data.data.decode('utf-8'))
        elif img_start is not None:
            decoded_data = decode(img_start)


        return img, result_data

    # def get_color_info(img, **k):
    #     y_limit = k.get("y_limit", (0, img.shape[0]))
    #     x_limit = k.get("x_limit", (0, img.shape[1]))
    #     threshold = k.get("threshold", 5000)

    #     bool_mask = 0  

    #     mask_region = img[y_limit[0]:y_limit[1], x_limit[0]:x_limit[1]]

    #     non_zero_area = cv2.countNonZero(mask_region)

    #     if non_zero_area > threshold:   bool_mask = 1
    #     else:   bool_mask = 0

    #     return img, (bool_mask, )



    # def detect_circles(img, **k):
    #     dp = k.get("dp", 1) 
    #     min_dist = k.get("min_dist", 20) 
    #     param1 = k.get("param1", 50)  # Canny 边缘检测的高阈值
    #     param2 = k.get("param2", 30)  # 霍夫圆检测的阈值
    #     min_radius = k.get("min_radius", 0) 
    #     max_radius = k.get("max_radius", 1000) 

    #     gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)

    #     circles = cv2.HoughCircles(
    #         gray,
    #         cv2.HOUGH_GRADIENT,
    #         dp=dp,
    #         minDist=min_dist,
    #         param1=param1,
    #         param2=param2,
    #         minRadius=min_radius,
    #         maxRadius=max_radius
    #     )

    #     detected_circles = []

    #     if circles is not None:
    #         circles = np.uint16(np.around(circles))
    #         for circle in circles[0, :]:
    #             center = (circle[0], circle[1]) 
    #             radius = circle[2]  
    #             detected_circles.append((center, radius))

    #     return detected_circles
