#include <opencv2/opencv.hpp>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

using namespace cv;
using namespace std;

// 为 8 位亮度值建立查找表，避免对每个像素重复计算幂函数。
Mat correctBrightness(const Mat& ycrcb, double gamma)
{
    Mat table(1, 256, CV_8U);
    for (int i = 0; i < 256; ++i)
    {
        double value = 255.0 * std::pow(i / 255.0, gamma);
        table.at<uchar>(0, i) = saturate_cast<uchar>(value);
    }

    // 每次都从原始 Y 通道开始，保留 Cr 和 Cb 两个色度通道。
    vector<Mat> channels;
    split(ycrcb, channels);
    LUT(channels[0], table, channels[0]);

    Mat corrected, result;
    merge(channels, corrected);
    cvtColor(corrected, result, COLOR_YCrCb2BGR);
    return result;
}

int main(int argc, char* argv[])
{
    // 支持从 VS 项目目录、解决方案目录和 x64 生成目录启动。
    string folder;
    Mat original;
    for (string dir : { "./", "EX2_3/", "../../EX2_3/" })
    {
        // 用宽字符路径打开中文文件名，再由 OpenCV 解码 PNG。
        wstring path = wstring(dir.begin(), dir.end()) + L"李竹老师超级帅.png";
        ifstream file(path.c_str(), ios::binary);
        if (!file)
            continue;

        vector<uchar> bytes((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        if (!bytes.empty())
            original = imdecode(bytes, IMREAD_COLOR);
        folder = dir;
        break;
    }
    if (original.empty())
    {
        cerr << "Cannot read 李竹老师超级帅.png.\n";
        return 1;
    }

    // 将亮度和色度分开，比较两种 Gamma 参数对暗部文字的影响。
    Mat ycrcb;
    cvtColor(original, ycrcb, COLOR_BGR2YCrCb);
    Mat gamma02 = correctBrightness(ycrcb, 0.2);
    Mat gamma03 = correctBrightness(ycrcb, 0.3);

    // 按原始分辨率保存，提高 JPEG 质量以保留微弱的亮度差异。
    vector<int> options = { IMWRITE_JPEG_QUALITY, 100 };
    if (!imwrite(folder + "result_gamma_02.jpg", gamma02, options) ||
        !imwrite(folder + "result_gamma_03.jpg", gamma03, options))
    {
        cerr << "Failed to save the corrected images.\n";
        return 1;
    }
    cout << "Saved both gamma results at " << original.size() << '\n';
    if (argc > 1 && string(argv[1]) == "--save")
        return 0;

    imshow("Original", original);
    imshow("Gamma 0.2", gamma02);
    imshow("Gamma 0.3", gamma03);
    waitKey(0);
    return 0;
}
