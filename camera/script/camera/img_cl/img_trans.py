import cv2
import numpy as np




# 所有的都是输入第一个参数为 img，返回处理后的图像（只有一个返回）
class img_trans:
    def to_gray(img):
        return cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)

    def to_canny(img, **k):
        min = k.get("min", 0)
        max = k.get("max", 255)
        apertureSize = k.get("apertureSize", 5)
        return cv2.Canny(img, min, max, apertureSize=apertureSize, L2gradient=True)

    # 
    def resize_img(img, **k):
        size = k.get("size", (320, 240))
        
        resized_img = cv2.resize(img, size)
        return resized_img

    # 高斯模糊，处理图像 + 核大小 + X方向标准差
    def filter_gaussianblur(img, **k):
        kernel = k.get("kernel", 5)
        sigmaX = k.get("sigmaX", 0)
        kernel = (kernel, kernel)  # 使用元组定义核大小
        return cv2.GaussianBlur(img, kernel, sigmaX)
        
    # 均值滤波
    def filter_blur(img, **p):
        k = p.get("k", 5)
        k = (k, k)
        return cv2.blur(img, k)

    # 中值滤波
    def filter_medianblur(img, **p):
        k = p.get("k", 5)
        return cv2.medianBlur(img, k)

    # 双边滤波
    def filter_bilateral(img, **k):
        d = k.get("d", 15)
        sigmaColor = k.get("sigmaColor", 75)
        sigmaSpace = k.get("sigmaSpace", 75)
        return cv2.bilateralFilter(img, d, sigmaColor, sigmaSpace)


    # 方形滤波
    def filter_box(img, **p):
        ksize = p.get("ksize", 5)
        ksize = (ksize, ksize)
        return cv2.boxFilter(img, -1, ksize)



    # 使用Clahe 增强对比度
    def contrast_clahe(img, **p):
        clipLimit = p.get("clipLimit", 2.0)
        tileGridSize = p.get("tileGridSize", 8)

        tileGridSize = (tileGridSize, tileGridSize)
        clahe = cv2.createCLAHE(clipLimit, tileGridSize)
        return clahe.apply(img)

    # 膨胀，膨胀边缘
    def mor_dilate(img, **k):
        kernel = k.get("kernel", 5)
        kernel = np.ones((kernel, kernel), np.uint8)
        return cv2.dilate(img, kernel, iterations = 1, borderType=cv2.BORDER_CONSTANT, borderValue=None)
    # 腐蚀，腐蚀边缘
    def mor_erode(img, **p):
        kernel = p.get("kernel", 5)
        kernel = np.ones((kernel, kernel), np.uint8)
        return cv2.erode(img, kernel, iterations = 1, borderType=cv2.BORDER_CONSTANT, borderValue=None)

    # 开运算，先腐蚀后膨胀，去噪，分离相连物体
    def mor_open(img, **p):
        kernel = p.get("kernel", 5)
        kernel = np.ones((kernel, kernel), np.uint8)
        return cv2.morphologyEx(img, cv2.MORPH_OPEN, kernel)
        
        
    # 闭运算，先膨胀后腐蚀，去噪，填补小孔，连接相近的物体
    def mor_close(img, **p):
        kernel = p.get("kernel", 5)
        kernel = np.ones((kernel, kernel), np.uint8)
        return cv2.morphologyEx(img, cv2.MORPH_CLOSE, kernel)

    # 梯度，膨胀减去腐蚀，突出边缘
    def mor_gradient(img, **p):
        kernel = p.get("kernel", 5)
        kernel = np.ones((kernel, kernel), np.uint8)
        return cv2.morphologyEx(img, cv2.MORPH_GRADIENT, kernel)

    # 顶帽，增强亮区域,特征提取,去噪
    def mor_tophat(img, **p):
        kernel = p.get("kernel", 5)
        kernel = np.ones((kernel, kernel), np.uint8)
        return cv2.morphologyEx(img, cv2.MORPH_TOPHAT, kernel)

    # 黑帽，闭增强暗区域,去噪
    def mor_blackhat(img, **p):
        kernel = p.get("kernel", 5)
        kernel = np.ones((kernel, kernel), np.uint8)
        return cv2.morphologyEx(img, cv2.MORPH_BLACKHAT, kernel)

    # 细化,骨架化
    def mor_thinning(img):
        return cv2.ximgproc.thinning(img)

    
    # 直方图均衡化（全局） 适用于灰度图像，增强对比度
    def contrast_hist_equalization(img):
        return cv2.equalizeHist(img)


    # hsv 范围限制
    def hsv_range_limit(img, **k):
        hsv = cv2.cvtColor(img, cv2.COLOR_BGR2HSV)
        
        lower = np.array(k.get('lower', [0, 0, 0]))
        upper = np.array(k.get('upper', [255, 255, 255]))

        mask = cv2.inRange(hsv, lower, upper)

        # mask = cv2.bitwise_not(mask)  # 取反，让黑色变白，其他变黑
        # result = cv2.bitwise_and(img, img, mask=mask)
        return mask

    