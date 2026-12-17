#include <opencv2/opencv.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

using namespace cv;
using namespace std;

// 将灰度归一化后做幂变换，再映射回 0~255。
uchar gammaValue(uchar gray)
{
    constexpr float exponent = 1.0f / 2.2f;
    return saturate_cast<uchar>(255.0f * std::pow(gray / 255.0f, exponent));
}

// 两种方法共用相同的遍历方式，只改变每个像素的映射操作。
template<typename Mapping>
void transformGray(const Mat& src, Mat& dst, Mapping mapping)
{
    for (int y = 0; y < src.rows; ++y)
    {
        const uchar* input = src.ptr<uchar>(y);
        uchar* output = dst.ptr<uchar>(y);
        for (int x = 0; x < src.cols; ++x)
            output[x] = mapping(input[x]);
    }
}

// 先预热，再取 21 次处理耗时的中位数，单位为微秒。
template<typename Operation>
double measureTime(Operation process)
{
    using Clock = chrono::steady_clock;
    array<double, 21> times;
    process();
    for (double& elapsed : times)
    {
        auto start = Clock::now();
        process();
        elapsed = chrono::duration<double, micro>(Clock::now() - start).count();
    }
    sort(times.begin(), times.end());
    return times[times.size() / 2];
}

int main(int argc, char* argv[])
{
    string folder;
    for (string dir : { "./", "EX2_1/", "../../EX2_1/" })
    {
        if (ifstream(dir + "face.png").good())
        {
            folder = dir;
            break;
        }
    }
    Mat src = imread(folder + "face.png", IMREAD_GRAYSCALE);
    if (src.empty())
    {
        cerr << "Cannot read face.png.\n";
        return 1;
    }

    // 方法一：每个像素都直接计算一次 Gamma 变换。
    Mat direct(src.size(), src.type());
    double directTime = measureTime([&]() {
        transformGray(src, direct, [](uchar value) { return gammaValue(value); });
    });

    // 方法二：提前算好 256 种灰度的映射，计时只包含遍历与查表。
    array<uchar, 256> lut;
    for (int i = 0; i < 256; ++i)
        lut[i] = gammaValue(static_cast<uchar>(i));

    Mat lookup(src.size(), src.type());
    double lutTime = measureTime([&]() {
        transformGray(src, lookup, [&lut](uchar value) { return lut[value]; });
    });

    // 在 JPEG 压缩之前逐像素检查计算结果。
    int differences = countNonZero(direct != lookup);
    cout << fixed << setprecision(2)
         << "Direct: " << directTime << " us\n"
         << "LUT: " << lutTime << " us\n";
    if (lutTime > 0)
        cout << "Speedup: " << directTime / lutTime << " x\n";
    cout << "Different pixels: " << differences << '\n';
    if (differences != 0)
        return 1;

    if (!imwrite(folder + "result_direct.jpg", direct) ||
        !imwrite(folder + "result_lut.jpg", lookup) ||
        !imwrite(folder + "result_gamma.jpg", lookup))
    {
        cerr << "Cannot save results.\n";
        return 1;
    }
    if (argc > 1 && string(argv[1]) == "--save")
        return 0;

    imshow("Original", src);
    imshow("Gamma - Direct", direct);
    imshow("Gamma - LUT", lookup);
    waitKey(0);
    return 0;
}
