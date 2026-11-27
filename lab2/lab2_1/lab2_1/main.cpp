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
constexpr double kMaxLineAngleDegrees = 20.0;
constexpr double kMinLineLengthRatio = 0.40;
constexpr double kMaxLineLengthRatio = 0.98;

struct DetectedLine {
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

void drawExtendedLine(cv::Mat& image, const DetectedLine& line, const cv::Scalar& color) {
    const double dx = std::cos(line.angle);
    const double dy = std::sin(line.angle);
    const double centerX = (line.first.x + line.second.x) / 2.0;
    const double centerY = (line.first.y + line.second.y) / 2.0;
    const double halfLength = std::hypot(image.cols, image.rows);

    cv::Point start(
        cvRound(centerX - halfLength * dx),
        cvRound(centerY - halfLength * dy));
    cv::Point end(
        cvRound(centerX + halfLength * dx),
        cvRound(centerY + halfLength * dy));
    if (cv::clipLine(image.size(), start, end)) {
        cv::line(image, start, end, color, 1, cv::LINE_AA);
    }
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

    const int lowThreshold = argc >= 4 ? std::stoi(argv[3]) : 35;
    const int highThreshold = argc >= 5 ? std::stoi(argv[4]) : 100;
    if (lowThreshold < 0 || highThreshold <= lowThreshold) {
        std::cerr << "Canny thresholds must satisfy 0 <= low < high.\n";
        return 1;
    }

    cv::Mat gray;
    cv::Mat blurred;
    cv::Mat edges;
    cv::cvtColor(source, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, blurred, cv::Size(3, 3), 0);
    cv::Canny(blurred, edges, lowThreshold, highThreshold, 3, true);

    std::vector<cv::Vec4i> segments;
    const double minLineLength = std::max(20.0, source.cols * kMinLineLengthRatio);
    cv::HoughLinesP(edges, segments, 1.0, kPi / 180.0, 20,
                    minLineLength, std::max(3.0, source.cols * 0.04));

    std::vector<DetectedLine> candidates;
    const double maxAngle = kMaxLineAngleDegrees * kPi / 180.0;
    const double minAllowedLength = source.cols * kMinLineLengthRatio;
    const double maxAllowedLength = source.cols * kMaxLineLengthRatio;
    for (const cv::Vec4i& segment : segments) {
        cv::Point first(segment[0], segment[1]);
        cv::Point second(segment[2], segment[3]);
        double dx = static_cast<double>(second.x - first.x);
        double dy = static_cast<double>(second.y - first.y);
        double length = std::hypot(dx, dy);
        double angle = std::atan2(dy, dx);

        if (angle > kPi / 2.0) {
            angle -= kPi;
        } else if (angle < -kPi / 2.0) {
            angle += kPi;
        }
        if (std::abs(angle) > maxAngle || length < minAllowedLength ||
            length > maxAllowedLength) {
            continue;
        }

        if (first.x > second.x) {
            std::swap(first, second);
        }
        const double midpointX = (first.x + second.x) / 2.0;
        const double midpointY = (first.y + second.y) / 2.0;
        const double normalOffset =
            -std::sin(angle) * midpointX + std::cos(angle) * midpointY;
        candidates.push_back({first, second, angle, length, normalOffset});
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const DetectedLine& left, const DetectedLine& right) {
                  return left.length > right.length;
              });

    std::vector<DetectedLine> outerLines;
    for (const DetectedLine& candidate : candidates) {
        bool duplicate = false;
        for (const DetectedLine& selected : outerLines) {
            if (std::abs(candidate.normalOffset - selected.normalOffset) < 5.0 &&
                std::abs(candidate.angle - selected.angle) < 8.0 * kPi / 180.0) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            outerLines.push_back(candidate);
        }
        if (outerLines.size() == 2) {
            break;
        }
    }

    if (outerLines.size() != 2) {
        std::cerr << "Could not detect both long outer edges. Try adjusting the Canny thresholds.\n";
        return 2;
    }

    std::sort(outerLines.begin(), outerLines.end(),
              [](const DetectedLine& left, const DetectedLine& right) {
                  return left.normalOffset < right.normalOffset;
              });

    cv::Mat lineResult = source.clone();
    const cv::Scalar lineColor(0, 255, 255);
    for (const DetectedLine& line : outerLines) {
        drawExtendedLine(lineResult, line, lineColor);
    }

    const fs::path edgePath = argc >= 3
        ? fs::path(argv[2])
        : imagePath.parent_path() / "lab2_1_canny_edges.jpg";
    const fs::path linePath = edgePath.parent_path() /
        (edgePath.stem().string() + "_lines.jpg");
    if (!cv::imwrite(edgePath.string(), edges)) {
        std::cerr << "Failed to save Canny edge image: " << edgePath.string() << '\n';
        return 1;
    }
    if (!cv::imwrite(linePath.string(), lineResult)) {
        std::cerr << "Failed to save line detection image: " << linePath.string() << '\n';
        return 1;
    }

    std::cout << "Detected outer lines: " << outerLines.size() << '\n'
              << "Canny edges: " << edgePath.string() << '\n'
              << "Line result: " << linePath.string() << '\n';

    const bool showWindows = argc < 6 || std::string(argv[5]) != "--no-display";
    if (showWindows) {
        cv::Mat enlargedEdges;
        cv::Mat enlargedResult;
        const cv::Size displaySize(source.cols * 6, source.rows * 6);
        cv::resize(edges, enlargedEdges, displaySize, 0, 0, cv::INTER_NEAREST);
        cv::resize(lineResult, enlargedResult, displaySize, 0, 0, cv::INTER_NEAREST);
        cv::imshow("Canny edges", enlargedEdges);
        cv::imshow("Outer line detection", enlargedResult);
        cv::waitKey(0);
    }
    return 0;
}
