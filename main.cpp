#include <opencv2/opencv.hpp>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace cv;
using namespace std;

// 在暗背景上提取亮零件，并平滑边缘。
Mat segmentPart(const Mat& image)
{
    Mat gray, binary;
    cvtColor(image, gray, COLOR_BGR2GRAY);
    GaussianBlur(gray, gray, Size(9, 9), 0);
    threshold(gray, binary, 0, 255, THRESH_BINARY | THRESH_OTSU);

    Mat kernel = getStructuringElement(MORPH_RECT, Size(5, 5));
    morphologyEx(binary, binary, MORPH_OPEN, kernel);
    morphologyEx(binary, binary, MORPH_CLOSE, kernel);
    return binary;
}

// parent 为 -1 时找最大外轮廓，指定零件轮廓时找其最大的孔。
int largestContour(const vector<vector<Point>>& contours,
                   const vector<Vec4i>& hierarchy, int parent)
{
    int best = -1;
    double maxArea = 0;
    for (int i = 0; i < static_cast<int>(contours.size()); ++i)
    {
        if (hierarchy[i][3] != parent)
            continue;

        double area = contourArea(contours[i]);
        if (area > maxArea)
        {
            best = i;
            maxArea = area;
        }
    }
    return best;
}

void drawHorizontalEdges(Mat& image, const Rect& box)
{
    const Scalar yellow(0, 255, 255);
    Point bottomRight = box.br() - Point(1, 1);
    line(image, box.tl(), Point(bottomRight.x, box.y), yellow, 2, LINE_AA);
    line(image, Point(box.x, bottomRight.y), bottomRight, yellow, 2, LINE_AA);
}

int main(int argc, char* argv[])
{
    // 支持从项目目录、解决方案目录或 x64 下的生成目录启动。
    string folder;
    for (string dir : { "./", "EX1_2/", "../../EX1_2/" })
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

    // 1. 通过最小外接矩形的长边确定旋转角度。
    vector<vector<Point>> contours;
    vector<Vec4i> hierarchy;
    Mat binary = segmentPart(image);
    findContours(binary, contours, hierarchy, RETR_CCOMP, CHAIN_APPROX_SIMPLE);
    int part = largestContour(contours, hierarchy, -1);
    if (part < 0)
    {
        cerr << "Part not found.\n";
        return 1;
    }

    RotatedRect box = minAreaRect(contours[part]);
    double angle = box.angle;
    if (box.size.height > box.size.width)
        angle -= 90.0;

    // 2. 将长边转到水平方向，重新分割并提取内外轮廓。
    Mat rotated;
    Mat rotation = getRotationMatrix2D(box.center, angle, 1.0);
    warpAffine(image, rotated, rotation, image.size(), INTER_CUBIC);
    binary = segmentPart(rotated);
    findContours(binary, contours, hierarchy, RETR_CCOMP, CHAIN_APPROX_SIMPLE);
    part = largestContour(contours, hierarchy, -1);
    int hole = part < 0 ? -1 : largestContour(contours, hierarchy, part);
    if (hole < 0)
    {
        cerr << "Cannot locate the part and its rectangular opening.\n";
        return 1;
    }

    // 3. 本图中矩形孔大于两个圆孔。标出四条水平边和右侧竖边。
    Rect outer = boundingRect(contours[part]);
    Rect inner = boundingRect(contours[hole]);
    Mat result = rotated.clone();
    drawHorizontalEdges(result, outer);
    drawHorizontalEdges(result, inner);
    Point corner = outer.br() - Point(1, 1);
    line(result, Point(corner.x, outer.y), corner, Scalar(0, 0, 255), 2, LINE_AA);

    // 4. 保存到原图所在的目录。
    if (!imwrite(folder + "binary_smooth.jpg", binary) ||
        !imwrite(folder + "result_5lines.jpg", result))
    {
        cerr << "Failed to save output images.\n";
        return 1;
    }
    cout << "Rotation: " << angle << " deg\n";
    if (argc > 1 && string(argv[1]) == "--save")
        return 0;

    imshow("Smooth Binary", binary);
    imshow("Five Lines", result);
    waitKey(0);
    return 0;
}
