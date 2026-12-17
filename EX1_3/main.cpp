#include <cmath>
#include <opencv2/opencv.hpp>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace cv;
using namespace std;

// 根据颜色差异分离照片，黑框和白底的三个通道数值都很接近。
Mat makePhotoMask(const Mat& image)
{
    vector<Mat> channels;
    split(image, channels);
    Mat difference, mask;
    Mat brightest, darkest;
    cv::max(channels[0], channels[1], brightest);
    cv::max(brightest, channels[2], brightest);
    cv::min(channels[0], channels[1], darkest);
    cv::min(darkest, channels[2], darkest);
    difference = brightest - darkest;
    threshold(difference, mask, 20, 255, THRESH_BINARY);

    // 闭运算填补细小缝隙，开运算去除孤立噪点。
    Mat kernel = getStructuringElement(MORPH_RECT, Size(5, 5));
    morphologyEx(mask, mask, MORPH_CLOSE, kernel, Point(-1, -1), 1, BORDER_CONSTANT, Scalar(0));
    morphologyEx(mask, mask, MORPH_OPEN, kernel);
    return mask;
}

// 从最大的彩色区域中找出照片四角，按左上、右上、右下、左下排列。
bool findPhotoCorners(const Mat& mask, vector<Point2f>& corners)
{
    vector<vector<Point>> contours;
    findContours(mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    if (contours.empty())
        return false;

    auto largest = max_element(contours.begin(), contours.end(),
        [](const auto& a, const auto& b) { return contourArea(a) < contourArea(b); });

    vector<Point> hull, polygon;
    convexHull(*largest, hull);
    approxPolyDP(hull, polygon, 0.02 * arcLength(hull, true), true);
    if (polygon.size() != 4 || !isContourConvex(polygon))
        return false;

    if (contourArea(polygon, true) < 0)
        reverse(polygon.begin(), polygon.end());
    auto topLeft = min_element(polygon.begin(), polygon.end(),
        [](Point a, Point b) { return a.x + a.y < b.x + b.y; });
    rotate(polygon.begin(), topLeft, polygon.end());
    corners.assign(polygon.begin(), polygon.end());
    return true;
}

int main(int argc, char* argv[])
{
    // 支持从 VS 项目目录、解决方案目录或生成目录运行。
    string folder;
    for (string dir : { "./", "EX1_3/", "../../EX1_3/" })
    {
        if (ifstream(dir + "Original.png").good())
        {
            folder = dir;
            break;
        }
    }

    Mat image = imread(folder + "Original.png");
    if (image.empty())
    {
        cerr << "Cannot read Original.png.\n";
        return 1;
    }

    Mat mask = makePhotoMask(image);
    vector<Point2f> corners;
    if (!findPhotoCorners(mask, corners))
    {
        cerr << "Cannot locate the four corners of the photo.\n";
        return 1;
    }

    // 用彩色区域的上下边估计倾角，旋转对象为包含白边的整张原图。
    Point2f direction = (corners[1] - corners[0]) + (corners[2] - corners[3]);
    double angle = std::atan2(direction.y, direction.x) * 180.0 / CV_PI;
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
    warpAffine(image, result, rotation, canvas, INTER_CUBIC, BORDER_CONSTANT, Scalar::all(0));
    cout << "Rotation: " << angle << " deg, canvas: " << canvas << '\n';

    if (!imwrite(folder + "binary.png", mask) || !imwrite(folder + "Resualt.png", result))
    {
        cerr << "Failed to save images.\n";
        return 1;
    }
    if (argc > 1 && string(argv[1]) == "--save")
        return 0;

    imshow("Original", image);
    imshow("Binary", mask);
    imshow("Corrected Photo", result);
    waitKey(0);
    return 0;
}
