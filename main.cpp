#include <opencv2/opencv.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace cv;
using namespace std;

// 只缩放预览窗口，保存的图像使用原始分辨率。
void showPreview(const string& title, const Mat& image)
{
    double scale = min({ 1.0, 800.0 / image.cols, 700.0 / image.rows });
    Mat preview;
    resize(image, preview, Size(), scale, scale, INTER_AREA);
    imshow(title, preview);
}

int main(int argc, char* argv[])
{
    string folder;
    Mat image;
    for (string dir : { "./", "EX1_4/", "../../EX1_4/", "../" })
    {
        for (string file : { "Original.jpg", "Original.png", "book.jpg" })
        {
            if (ifstream(dir + file).good())
            {
                image = imread(dir + file);
                if (!image.empty())
                    break;
            }
        }
        if (!image.empty())
        {
            folder = dir;
            break;
        }
    }
    if (image.empty())
    {
        cerr << "Cannot read Original.jpg, Original.png or book.jpg.\n";
        return 1;
    }

    // 蓝色书封的 B 分量高于 R，使用有方向的差值排除偏黄的木纹。
    vector<Mat> channels;
    split(image, channels);
    Mat diff, mask;
    subtract(channels[0], channels[2], diff);
    threshold(diff, mask, 40, 255, THRESH_BINARY);
    Mat kernel = getStructuringElement(MORPH_RECT, Size(9, 9));
    morphologyEx(mask, mask, MORPH_CLOSE, kernel);

    // 用最大外轮廓的最小外接矩形估计书本姿态。
    vector<vector<Point>> contours;
    findContours(mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    auto book = max_element(contours.begin(), contours.end(),
        [](const auto& a, const auto& b) { return contourArea(a) < contourArea(b); });
    if (book == contours.end() || contourArea(*book) == 0)
    {
        cerr << "Blue book not found.\n";
        return 1;
    }

    // 令书本短边水平，并将旋转角限制到正负 90 度以内。
    Point2f corners[4];
    minAreaRect(*book).points(corners);
    Point2f direction = corners[1] - corners[0];
    Point2f other = corners[2] - corners[1];
    if (norm(other) < norm(direction))
        direction = other;
    double angle = std::atan2(direction.y, direction.x) * 180.0 / CV_PI;
    if (angle > 90)
        angle -= 180;
    if (angle < -90)
        angle += 180;

    // 绕原图中心旋转，完整保留桌面和书本。

    Point2f center((image.cols - 1) * 0.5f, (image.rows - 1) * 0.5f);
    Mat rotation = getRotationMatrix2D(center, angle, 1.0);

    // 扩大画布，保留旋转后的四个角，并把原图中心对齐到新画布中心。
    double cosA = std::abs(rotation.at<double>(0, 0));
    double sinA = std::abs(rotation.at<double>(0, 1));
    Size canvas(cvCeil(image.cols * cosA + image.rows * sinA),
                cvCeil(image.rows * cosA + image.cols * sinA));
    rotation.at<double>(0, 2) += (canvas.width - 1) * 0.5 - center.x;
    rotation.at<double>(1, 2) += (canvas.height - 1) * 0.5 - center.y;

    Mat result;
    warpAffine(image, result, rotation, canvas, INTER_CUBIC, BORDER_CONSTANT, Scalar::all(255));
    cout << "Rotation: " << angle << " deg, canvas: " << canvas << '\n';

    if (!imwrite(folder + "binary.png", mask) || !imwrite(folder + "Resualt.png", result))
    {
        cerr << "Failed to save images.\n";
        return 1;
    }
    if (argc > 1 && string(argv[1]) == "--save")
        return 0;

    showPreview("Original", image);
    showPreview("Binary", mask);
    showPreview("Corrected Book", result);
    waitKey(0);
    return 0;
}
