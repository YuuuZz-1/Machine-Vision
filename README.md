# EX2_2 · 彩色图像直方图均衡化

比较两种增强方法。第一种分别均衡化 B、G、R 三个通道，第二种将图像转换到 YCrCb 空间，仅均衡化亮度 Y。可对照墙面和人物肤色，观察两种处理对颜色的影响。

## 运行方法

使用 Visual Studio 2022 和 OpenCV 4.6.0，在 x64 控制台项目中添加 [main.cpp](main.cpp)，配置 OpenCV 头文件、库和运行时 DLL。将原图 `Original.png` 放在程序工作目录，保留文件名。

运行后会保存结果并打开预览窗口。按任意键退出。使用 `--save` 参数可只保存图片。

## 原图

![Original.png](Original.png)

## 处理结果

### BGR 三通道均衡化

![BGR 三通道均衡化](result_eq_bgr.png)

### YCrCb 亮度均衡化

![YCrCb 亮度均衡化](result_eq_ycrcb.png)
