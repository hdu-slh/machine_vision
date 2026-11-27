#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/geometry/2d.hpp>

#include <algorithm>
#include <array>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {
constexpr char kDefaultImageName[] = "dddc269b6db8ee939c9d0ea76b73fa73.jpg";
constexpr int kMinBlueHue = 85;
constexpr int kMaxBlueHue = 140;
constexpr int kMinSaturation = 35;
constexpr int kMinValue = 25;
constexpr int kClosingKernelSize = 31;

fs::path findDefaultImage(const char* executablePath) {
    fs::path directory = fs::current_path();
    for (int i = 0; i < 6 && !directory.empty(); ++i) {
        const fs::path candidate = directory / kDefaultImageName;
        if (fs::exists(candidate)) {
            return candidate;
        }
        directory = directory.parent_path();
    }

    directory = fs::absolute(executablePath).parent_path();
    for (int i = 0; i < 8 && !directory.empty(); ++i) {
        const fs::path candidate = directory / kDefaultImageName;
        if (fs::exists(candidate)) {
            return candidate;
        }
        directory = directory.parent_path();
    }
    return {};
}

std::array<cv::Point2f, 4> orderCorners(const std::vector<cv::Point>& polygon) {
    std::array<cv::Point2f, 4> points;
    for (std::size_t i = 0; i < points.size(); ++i) {
        points[i] = cv::Point2f(static_cast<float>(polygon[i].x),
                                static_cast<float>(polygon[i].y));
    }

    const auto sum = [](const cv::Point2f& point) { return point.x + point.y; };
    const auto difference = [](const cv::Point2f& point) { return point.y - point.x; };
    const auto topLeft = std::min_element(points.begin(), points.end(),
        [&](const cv::Point2f& left, const cv::Point2f& right) {
            return sum(left) < sum(right);
        });
    const auto bottomRight = std::max_element(points.begin(), points.end(),
        [&](const cv::Point2f& left, const cv::Point2f& right) {
            return sum(left) < sum(right);
        });
    const auto topRight = std::min_element(points.begin(), points.end(),
        [&](const cv::Point2f& left, const cv::Point2f& right) {
            return difference(left) < difference(right);
        });
    const auto bottomLeft = std::max_element(points.begin(), points.end(),
        [&](const cv::Point2f& left, const cv::Point2f& right) {
            return difference(left) < difference(right);
        });
    return {*topLeft, *topRight, *bottomRight, *bottomLeft};
}
}  // namespace

int main(int argc, char* argv[]) {
    const fs::path imagePath = argc >= 2
        ? fs::path(argv[1])
        : findDefaultImage(argv[0]);
    if (imagePath.empty()) {
        std::cerr << "Default image not found. Pass an image path as an argument.\n";
        return 1;
    }

    const cv::Mat source = cv::imread(imagePath.string(), cv::IMREAD_COLOR);
    if (source.empty()) {
        std::cerr << "Failed to load image: " << imagePath.string() << '\n';
        return 1;
    }

    cv::Mat hsv;
    cv::Mat blueMask;
    cv::cvtColor(source, hsv, cv::COLOR_BGR2HSV);
    cv::inRange(hsv,
                cv::Scalar(kMinBlueHue, kMinSaturation, kMinValue),
                cv::Scalar(kMaxBlueHue, 255, 255), blueMask);

    const cv::Mat closingKernel = cv::getStructuringElement(
        cv::MORPH_ELLIPSE, cv::Size(kClosingKernelSize, kClosingKernelSize));
    cv::morphologyEx(blueMask, blueMask, cv::MORPH_CLOSE,
                     closingKernel, cv::Point(-1, -1), 2);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(blueMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    if (contours.empty()) {
        std::cerr << "Could not detect the blue book cover.\n";
        return 2;
    }

    const auto largestContour = std::max_element(
        contours.begin(), contours.end(),
        [](const std::vector<cv::Point>& left, const std::vector<cv::Point>& right) {
            return cv::contourArea(left) < cv::contourArea(right);
        });
    const double contourArea = cv::contourArea(*largestContour);
    if (contourArea < source.total() * 0.15) {
        std::cerr << "The detected blue region is too small to be the book cover.\n";
        return 2;
    }

    std::vector<cv::Point> hull;
    cv::convexHull(*largestContour, hull);
    std::vector<cv::Point> polygon;
    cv::approxPolyDP(hull, polygon, 0.01 * cv::arcLength(hull, true), true);
    if (polygon.size() != 4) {
        const cv::RotatedRect bounds = cv::minAreaRect(*largestContour);
        cv::Point2f corners[4];
        bounds.points(corners);
        polygon.assign(corners, corners + 4);
    }

    const std::array<cv::Point2f, 4> sourceCorners = orderCorners(polygon);
    const double topWidth = cv::norm(sourceCorners[1] - sourceCorners[0]);
    const double bottomWidth = cv::norm(sourceCorners[2] - sourceCorners[3]);
    const double leftHeight = cv::norm(sourceCorners[3] - sourceCorners[0]);
    const double rightHeight = cv::norm(sourceCorners[2] - sourceCorners[1]);
    const double coverWidth = (topWidth + bottomWidth) / 2.0;
    const double coverHeight = (leftHeight + rightHeight) / 2.0;
    if (coverWidth < 1.0 || coverHeight < 1.0) {
        std::cerr << "Invalid book boundary geometry.\n";
        return 2;
    }

    const double scale = std::min(
        (source.cols - 1.0) / coverWidth,
        (source.rows - 1.0) / coverHeight);
    const double outputWidth = coverWidth * scale;
    const double outputHeight = coverHeight * scale;
    const float offsetX = static_cast<float>((source.cols - 1.0 - outputWidth) / 2.0);
    const float offsetY = static_cast<float>((source.rows - 1.0 - outputHeight) / 2.0);
    const std::array<cv::Point2f, 4> destinationCorners = {
        cv::Point2f(offsetX, offsetY),
        cv::Point2f(offsetX + static_cast<float>(outputWidth), offsetY),
        cv::Point2f(offsetX + static_cast<float>(outputWidth),
                    offsetY + static_cast<float>(outputHeight)),
        cv::Point2f(offsetX, offsetY + static_cast<float>(outputHeight))};

    cv::Mat coverMask = cv::Mat::zeros(source.size(), CV_8UC1);
    std::array<cv::Point, 4> integerCorners;
    for (std::size_t i = 0; i < integerCorners.size(); ++i) {
        integerCorners[i] = cv::Point(cvRound(sourceCorners[i].x),
                                      cvRound(sourceCorners[i].y));
    }
    cv::fillConvexPoly(coverMask, integerCorners.data(),
                       static_cast<int>(integerCorners.size()), cv::Scalar(255));

    cv::Mat isolatedCover(source.size(), source.type(), cv::Scalar(255, 255, 255));
    source.copyTo(isolatedCover, coverMask);

    const std::array<cv::Point2f, 3> affineSource = {
        sourceCorners[0], sourceCorners[1], sourceCorners[3]};
    const std::array<cv::Point2f, 3> affineDestination = {
        destinationCorners[0], destinationCorners[1], destinationCorners[3]};
    const cv::Mat affineTransform = cv::getAffineTransform(
        affineSource.data(), affineDestination.data());
    cv::Mat affineCorrected;
    cv::warpAffine(isolatedCover, affineCorrected, affineTransform, source.size(),
                   cv::INTER_CUBIC, cv::BORDER_CONSTANT, cv::Scalar(255, 255, 255));

    const cv::Mat perspectiveTransform = cv::getPerspectiveTransform(
        sourceCorners.data(), destinationCorners.data());
    cv::Mat perspectiveCorrected;
    cv::warpPerspective(isolatedCover, perspectiveCorrected, perspectiveTransform,
                        source.size(), cv::INTER_CUBIC,
                        cv::BORDER_CONSTANT, cv::Scalar(255, 255, 255));

    cv::Mat affineMask;
    cv::Mat perspectiveMask;
    cv::warpAffine(coverMask, affineMask, affineTransform, source.size(),
                  cv::INTER_NEAREST, cv::BORDER_CONSTANT, cv::Scalar(0));
    cv::warpPerspective(coverMask, perspectiveMask, perspectiveTransform,
                        source.size(), cv::INTER_NEAREST,
                        cv::BORDER_CONSTANT, cv::Scalar(0));
    cv::Mat affineCanvas(source.size(), source.type(), cv::Scalar(255, 255, 255));
    cv::Mat perspectiveCanvas(source.size(), source.type(), cv::Scalar(255, 255, 255));
    affineCorrected.copyTo(affineCanvas, affineMask);
    perspectiveCorrected.copyTo(perspectiveCanvas, perspectiveMask);
    affineCorrected = affineCanvas;
    perspectiveCorrected = perspectiveCanvas;

    const double topEdgeAngle = std::atan2(
        sourceCorners[1].y - sourceCorners[0].y,
        sourceCorners[1].x - sourceCorners[0].x) * 180.0 / CV_PI;
    const fs::path outputBase = argc >= 3
        ? fs::path(argv[2])
        : imagePath.parent_path() / "lab2_4_corrected.jpg";
    const std::string outputStem = outputBase.stem().string();
    const std::string outputExtension = outputBase.extension().empty()
        ? ".jpg"
        : outputBase.extension().string();
    const fs::path affinePath = outputBase.parent_path() /
        (outputStem + "_affine" + outputExtension);
    const fs::path perspectivePath = outputBase.parent_path() /
        (outputStem + "_perspective" + outputExtension);

    if (!cv::imwrite(affinePath.string(), affineCorrected)) {
        std::cerr << "Failed to save affine-corrected image: " << affinePath.string() << '\n';
        return 1;
    }
    if (!cv::imwrite(perspectivePath.string(), perspectiveCorrected)) {
        std::cerr << "Failed to save perspective-corrected image: "
                  << perspectivePath.string() << '\n';
        return 1;
    }

    std::cout << "Estimated top-edge angle: " << topEdgeAngle << " degrees\n"
              << "Output size: " << source.cols << 'x' << source.rows << '\n'
              << "Affine result: " << affinePath.string() << '\n'
              << "Perspective result: " << perspectivePath.string() << '\n';

    const bool showWindows = argc < 4 || std::string(argv[3]) != "--no-display";
    if (showWindows) {
        cv::imshow("Original image", source);
        cv::imshow("Affine correction", affineCorrected);
        cv::imshow("Perspective correction", perspectiveCorrected);
        cv::waitKey(0);
    }
    return 0;
}
