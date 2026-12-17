#include <opencv2/opencv.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[])
{
    // 兼容从 VS 项目目录、解决方案目录或 x64/Debug 目录启动。
    cv::Mat image;
    std::string outputDir;
    for (const char* path : { "Original.png", "EX1_1/Original.png", "../../EX1_1/Original.png" })
    {
        if (std::ifstream(path).good())
        {
            image = cv::imread(path);
            const std::string inputPath = path;
            outputDir = inputPath.substr(0, inputPath.find_last_of('/') + 1);
            break;
        }
    }
    if (image.empty())
    {
        std::cerr << "Cannot read Original.png. Check the solution directory.\n";
        return 1;
    }

    // 中值滤波抑制背景噪声，Otsu 自动确定亮零件与暗背景的分割阈值。
    cv::Mat gray, binary;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    cv::medianBlur(gray, gray, 9);
    cv::threshold(gray, binary, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);

    // 只提取外轮廓，忽略零件内部的矩形孔和圆孔。
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(binary, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    auto part = std::max_element(contours.begin(), contours.end(),
        [](const auto& a, const auto& b) {
            return cv::contourArea(a) < cv::contourArea(b);
        });
    if (part == contours.end() || cv::contourArea(*part) == 0)
    {
        std::cerr << "No valid part detected.\n";
        return 1;
    }

    // 最小外接矩形的长边表示零件方向，短边表示两条平行边之间的距离。
    cv::Point2f corners[4];
    cv::minAreaRect(*part).points(corners);
    cv::Point2f direction = corners[1] - corners[0];
    cv::Point2f across = corners[3] - corners[0];
    if (cv::norm(direction) < cv::norm(across))
        std::swap(direction, across);

    const double width = cv::norm(across);
    const double tilt = std::atan2(std::abs(direction.y), std::abs(direction.x))
                        * 180.0 / CV_PI;

    // 沿长边向两端延伸，OpenCV 会将直线裁剪到图像边界。
    cv::Mat result = image.clone();
    const cv::Scalar yellow(0, 255, 255);
    const double diagonal = std::hypot(image.cols, image.rows);
    const cv::Point2f offset = direction * static_cast<float>(diagonal / cv::norm(direction));
    for (const auto& start : { corners[0], corners[0] + across })
        cv::line(result, start - offset, start + offset, yellow, 2, cv::LINE_AA);

    const std::string angleText = cv::format("Tilt Angle: %.2f deg", tilt);
    const std::string widthText = cv::format("Width: %.2f px", width);
    std::cout << angleText << '\n' << widthText << '\n';
    cv::putText(result, angleText, {20, 40}, cv::FONT_HERSHEY_SIMPLEX, 0.7, yellow, 2, cv::LINE_AA);
    cv::putText(result, widthText, {20, 70}, cv::FONT_HERSHEY_SIMPLEX, 0.7, yellow, 2, cv::LINE_AA);

    // 将二值图和标注结果保存到解决方案下的 EX1_1 项目目录。
    if (!cv::imwrite(outputDir + "debug_binary.png", binary) ||
        !cv::imwrite(outputDir + "debug_result.png", result))
    {
        std::cerr << "Failed to save images in " << outputDir << '\n';
        return 1;
    }

    if (argc > 1 && std::string(argv[1]) == "--save")
        return 0;

    cv::imshow("Binary", binary);
    cv::imshow("Result", result);
    cv::waitKey(0);
    return 0;
}
