#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/geometry/2d.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {
constexpr char kDefaultImageName[] = "4029dcd8dcca0fddbdcff873e59c9a34.jpg";
constexpr int kBackgroundThreshold = 245;
constexpr int kFrameMargin = 3;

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

std::array<cv::Point2f, 4> orderCorners(const cv::RotatedRect& rectangle) {
    cv::Point2f raw[4];
    rectangle.points(raw);
    std::array<cv::Point2f, 4> corners = {raw[0], raw[1], raw[2], raw[3]};

    const auto sum = [](const cv::Point2f& point) { return point.x + point.y; };
    const auto difference = [](const cv::Point2f& point) { return point.y - point.x; };

    const auto topLeft = std::min_element(corners.begin(), corners.end(),
        [&](const cv::Point2f& left, const cv::Point2f& right) {
            return sum(left) < sum(right);
        });
    const auto bottomRight = std::max_element(corners.begin(), corners.end(),
        [&](const cv::Point2f& left, const cv::Point2f& right) {
            return sum(left) < sum(right);
        });
    const auto topRight = std::min_element(corners.begin(), corners.end(),
        [&](const cv::Point2f& left, const cv::Point2f& right) {
            return difference(left) < difference(right);
        });
    const auto bottomLeft = std::max_element(corners.begin(), corners.end(),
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

    cv::Mat gray;
    cv::Mat foreground;
    cv::cvtColor(source, gray, cv::COLOR_BGR2GRAY);
    cv::threshold(gray, foreground, kBackgroundThreshold, 255, cv::THRESH_BINARY_INV);
    cv::rectangle(foreground,
                  cv::Rect(0, 0, foreground.cols, foreground.rows),
                  cv::Scalar(0), kFrameMargin);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(foreground, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    if (contours.empty()) {
        std::cerr << "Could not detect the image boundary.\n";
        return 2;
    }

    const auto largestContour = std::max_element(
        contours.begin(), contours.end(),
        [](const std::vector<cv::Point>& left, const std::vector<cv::Point>& right) {
            return cv::contourArea(left) < cv::contourArea(right);
        });
    const double contourArea = cv::contourArea(*largestContour);
    if (contourArea < source.total() * 0.25) {
        std::cerr << "Detected foreground is too small to be the image boundary.\n";
        return 2;
    }

    const cv::RotatedRect rotatedBounds = cv::minAreaRect(*largestContour);
    const std::array<cv::Point2f, 4> sourceCorners = orderCorners(rotatedBounds);
    const std::array<cv::Point2f, 4> destinationCorners = {
        cv::Point2f(0.0f, 0.0f),
        cv::Point2f(static_cast<float>(source.cols - 1), 0.0f),
        cv::Point2f(static_cast<float>(source.cols - 1), static_cast<float>(source.rows - 1)),
        cv::Point2f(0.0f, static_cast<float>(source.rows - 1))};

    const std::array<cv::Point2f, 3> affineSource = {
        sourceCorners[0], sourceCorners[1], sourceCorners[3]};
    const std::array<cv::Point2f, 3> affineDestination = {
        destinationCorners[0], destinationCorners[1], destinationCorners[3]};
    const cv::Mat affineTransform = cv::getAffineTransform(
        affineSource.data(), affineDestination.data());
    cv::Mat affineCorrected;
    cv::warpAffine(source, affineCorrected, affineTransform, source.size(),
                   cv::INTER_CUBIC, cv::BORDER_CONSTANT, cv::Scalar(255, 255, 255));

    const cv::Mat perspectiveTransform = cv::getPerspectiveTransform(
        sourceCorners.data(), destinationCorners.data());
    cv::Mat perspectiveCorrected;
    cv::warpPerspective(source, perspectiveCorrected, perspectiveTransform, source.size(),
                        cv::INTER_CUBIC, cv::BORDER_CONSTANT, cv::Scalar(255, 255, 255));

    const double topEdgeAngle = std::atan2(
        sourceCorners[1].y - sourceCorners[0].y,
        sourceCorners[1].x - sourceCorners[0].x) * 180.0 / CV_PI;
    const fs::path outputBase = argc >= 3
        ? fs::path(argv[2])
        : imagePath.parent_path() / "lab2_3_corrected.jpg";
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

    std::cout << "Estimated skew angle: " << topEdgeAngle << " degrees\n"
              << "Output size: " << affineCorrected.cols << 'x' << affineCorrected.rows << '\n'
              << "Affine result: " << affinePath.string() << '\n'
              << "Perspective result: " << perspectivePath.string() << '\n';

    const bool showWindow = argc < 4 || std::string(argv[3]) != "--no-display";
    if (showWindow) {
        cv::imshow("Original image", source);
        cv::imshow("Affine correction", affineCorrected);
        cv::imshow("Perspective correction", perspectiveCorrected);
        cv::waitKey(0);
    }
    return 0;
}
