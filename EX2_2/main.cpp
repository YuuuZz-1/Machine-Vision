#include <opencv2/opencv.hpp>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace cv;
using namespace std;

// 方法一：独立均衡化蓝、绿、红三个通道，再合成彩色图像。
Mat equalizeBGR(const Mat& image)
{
    vector<Mat> channels;
    split(image, channels);
    for (Mat& channel : channels)
        equalizeHist(channel, channel);

    Mat result;
    merge(channels, result);
    return result;
}

// 方法二：在 YCrCb 空间仅对亮度 Y 做均衡化，保留 Cr 和 Cb 色度分量。
Mat equalizeLuminance(const Mat& image)
{
    Mat ycrcb;
    cvtColor(image, ycrcb, COLOR_BGR2YCrCb);
    vector<Mat> channels;
    split(ycrcb, channels);
    equalizeHist(channels[0], channels[0]);
    merge(channels, ycrcb);

    Mat result;
    cvtColor(ycrcb, result, COLOR_YCrCb2BGR);
    return result;
}

int main(int argc, char* argv[])
{
    // 兼容从项目目录、解决方案目录以及 x64 生成目录运行。
    string folder;
    for (string dir : { "./", "EX2_2/", "../../EX2_2/" })
    {
        if (ifstream(dir + "Original.png").good())
        {
            folder = dir;
            break;
        }
    }

    Mat original = imread(folder + "Original.png", IMREAD_COLOR);
    if (original.empty())
    {
        cerr << "Cannot read Original.png.\n";
        return 1;
    }

    Mat bgr = equalizeBGR(original);
    Mat luminance = equalizeLuminance(original);
    if (!imwrite(folder + "result_eq_bgr.png", bgr) ||
        !imwrite(folder + "result_eq_ycrcb.png", luminance))
    {
        cerr << "Cannot save the equalized images.\n";
        return 1;
    }
    cout << "Saved both results at " << original.cols << " x " << original.rows << '\n';
    if (argc > 1 && string(argv[1]) == "--save")
        return 0;

    // 仅缩小对比预览，保存的两幅图使用原始尺寸。
    Mat comparison;
    hconcat(vector<Mat>{ original, bgr, luminance }, comparison);
    double scale = min({ 1.0, 1350.0 / comparison.cols, 720.0 / comparison.rows });
    Mat preview;
    resize(comparison, preview, Size(), scale, scale, INTER_AREA);
    imshow("Original  |  BGR  |  YCrCb (Y only)", preview);
    waitKey(0);
    return 0;
}
