#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {
constexpr char kDefaultImageName[] = "de5ff6f2afd5415d21dac30d841621b4.jpg";
constexpr double kPi = 3.14159265358979323846;

struct LineSegment {
    cv::Point first;
    cv::Point second;
    double angle;
    double length;
    double normalOffset;
};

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

double normalizedAngle(const cv::Vec4i& line) {
    double angle = std::atan2(line[3] - line[1], line[2] - line[0]);
    if (angle > kPi / 2.0) {
        angle -= kPi;
    } else if (angle < -kPi / 2.0) {
        angle += kPi;
    }
    return angle;
}

LineSegment makeSegment(const cv::Vec4i& line, double angle) {
    cv::Point first(line[0], line[1]);
    cv::Point second(line[2], line[3]);
    if (first.x > second.x || (std::abs(angle) > kPi / 4.0 && first.y > second.y)) {
        std::swap(first, second);
    }

    const double dx = second.x - first.x;
    const double dy = second.y - first.y;
    const double midpointX = (first.x + second.x) / 2.0;
    const double midpointY = (first.y + second.y) / 2.0;
    const double offset = -std::sin(angle) * midpointX + std::cos(angle) * midpointY;
    return {first, second, angle, std::hypot(dx, dy), offset};
}

std::vector<LineSegment> removeDuplicates(const std::vector<LineSegment>& input) {
    std::vector<LineSegment> sorted = input;
    std::sort(sorted.begin(), sorted.end(),
              [](const LineSegment& left, const LineSegment& right) {
                  return left.length > right.length;
              });

    std::vector<LineSegment> result;
    for (const LineSegment& candidate : sorted) {
        bool duplicate = false;
        for (const LineSegment& selected : result) {
            if (std::abs(candidate.normalOffset - selected.normalOffset) < 4.0 &&
                std::abs(candidate.angle - selected.angle) < 8.0 * kPi / 180.0) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            result.push_back(candidate);
        }
    }
    return result;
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
    cv::Mat blurred;
    cv::Mat edges;
    cv::cvtColor(source, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, blurred, cv::Size(3, 3), 0);
    cv::Canny(blurred, edges, 35, 100, 3, true);

    std::vector<cv::Vec4i> houghLines;
    cv::setRNGSeed(0);
    cv::HoughLinesP(edges, houghLines, 1.0, kPi / 180.0, 9,
                    std::max(12.0, source.cols * 0.11),
                    std::max(5.0, source.cols * 0.046));

    std::vector<LineSegment> horizontalCandidates;
    std::vector<LineSegment> verticalCandidates;
    for (const cv::Vec4i& line : houghLines) {
        const double angle = normalizedAngle(line);
        const LineSegment segment = makeSegment(line, angle);

        if (std::abs(angle) <= 20.0 * kPi / 180.0 &&
            segment.length >= source.cols * 0.17 &&
            segment.length <= source.cols * 0.98) {
            horizontalCandidates.push_back(segment);
        } else if (std::abs(angle) >= 70.0 * kPi / 180.0 &&
                   segment.length >= source.rows * 0.40 &&
                   segment.length <= source.rows * 0.90) {
            verticalCandidates.push_back(segment);
        }
    }

    std::vector<LineSegment> horizontalLines = removeDuplicates(horizontalCandidates);
    std::vector<LineSegment> verticalLines = removeDuplicates(verticalCandidates);
    std::sort(horizontalLines.begin(), horizontalLines.end(),
              [](const LineSegment& left, const LineSegment& right) {
                  return left.normalOffset < right.normalOffset;
              });
    std::sort(verticalLines.begin(), verticalLines.end(),
              [](const LineSegment& left, const LineSegment& right) {
                  return left.length > right.length;
              });

    if (horizontalLines.size() < 4 || verticalLines.empty()) {
        std::cerr << "Could not detect all expected part edges. Adjust the Hough parameters.\n";
        return 2;
    }

    cv::Mat result = source.clone();
    const cv::Scalar lineColor(0, 255, 255);
    constexpr int kLineThickness = 1;
    for (std::size_t i = 0; i < 4; ++i) {
        cv::line(result, horizontalLines[i].first, horizontalLines[i].second,
                 lineColor, kLineThickness, cv::LINE_AA);
    }
    cv::line(result, verticalLines.front().first, verticalLines.front().second,
             lineColor, kLineThickness, cv::LINE_AA);

    const fs::path outputPath = argc >= 3
        ? fs::path(argv[2])
        : imagePath.parent_path() / "lab2_2_line_detection.jpg";
    if (!cv::imwrite(outputPath.string(), result)) {
        std::cerr << "Failed to save line detection image: " << outputPath.string() << '\n';
        return 1;
    }

    std::cout << "Detected part edges: 5 line segments\n"
              << "Result image: " << outputPath.string() << '\n';

    const bool showWindow = argc < 4 || std::string(argv[3]) != "--no-display";
    if (showWindow) {
        cv::Mat enlarged;
        cv::resize(result, enlarged,
                   cv::Size(source.cols * 6, source.rows * 6),
                   0, 0, cv::INTER_NEAREST);
        cv::imshow("Part line detection", enlarged);
        cv::waitKey(0);
    }
    return 0;
}
