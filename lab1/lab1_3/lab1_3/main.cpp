#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {
constexpr int kMinHoleArea = 1200;
constexpr int kMaxHoleArea = 8000;
constexpr int kMinHoleSide = 35;
constexpr int kMaxHoleSide = 110;
constexpr double kMinAspectRatio = 0.75;
constexpr double kMaxAspectRatio = 1.25;
constexpr char kDefaultImageName[] =
    "lQDPJxkbPzjtq1nNAmbNAzKw76JKaphMNtUKxn6hc7BGAA_818_614.jpg";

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
}  // namespace

int main(int argc, char* argv[]) {
    const fs::path imagePath = argc >= 2
        ? fs::path(argv[1])
        : findDefaultImage(argv[0]);
    if (imagePath.empty()) {
        std::cerr << "Default image not found. Pass an image path as an argument.\n";
        return 1;
    }

    const cv::Mat image = cv::imread(imagePath.string(), cv::IMREAD_COLOR);
    if (image.empty()) {
        std::cerr << "Failed to load image: " << imagePath.string() << '\n';
        return 1;
    }

    cv::Mat gray;
    cv::Mat blurred;
    cv::Mat binary;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, blurred, cv::Size(7, 7), 0);
    cv::threshold(blurred, binary, 0, 255,
                  cv::THRESH_BINARY_INV | cv::THRESH_OTSU);

    cv::Mat labels;
    cv::Mat stats;
    cv::Mat centroids;
    const int componentCount = cv::connectedComponentsWithStats(
        binary, labels, stats, centroids, 8, CV_32S);

    std::vector<int> holes;
    for (int label = 1; label < componentCount; ++label) {
        const int area = stats.at<int>(label, cv::CC_STAT_AREA);
        const int width = stats.at<int>(label, cv::CC_STAT_WIDTH);
        const int height = stats.at<int>(label, cv::CC_STAT_HEIGHT);
        const double aspectRatio = static_cast<double>(width) / height;

        if (area >= kMinHoleArea && area <= kMaxHoleArea &&
            width >= kMinHoleSide && width <= kMaxHoleSide &&
            height >= kMinHoleSide && height <= kMaxHoleSide &&
            aspectRatio >= kMinAspectRatio && aspectRatio <= kMaxAspectRatio) {
            holes.push_back(label);
        }
    }

    cv::Mat result = image.clone();
    for (std::size_t i = 0; i < holes.size(); ++i) {
        const int label = holes[i];
        const int x = stats.at<int>(label, cv::CC_STAT_LEFT);
        const int y = stats.at<int>(label, cv::CC_STAT_TOP);
        const int width = stats.at<int>(label, cv::CC_STAT_WIDTH);
        const int height = stats.at<int>(label, cv::CC_STAT_HEIGHT);
        const cv::Point center(
            static_cast<int>(centroids.at<double>(label, 0)),
            static_cast<int>(centroids.at<double>(label, 1)));

        cv::rectangle(result, cv::Rect(x, y, width, height), cv::Scalar(0, 180, 0), 2);
        cv::circle(result, center, 4, cv::Scalar(0, 0, 255), cv::FILLED);
        cv::putText(result, std::to_string(i + 1), center + cv::Point(6, -6),
                    cv::FONT_HERSHEY_SIMPLEX, 0.65, cv::Scalar(0, 0, 255), 2);
    }

    const fs::path outputPath = argc >= 3
        ? fs::path(argv[2])
        : imagePath.parent_path() / "round_hole_count_result.jpg";
    if (!cv::imwrite(outputPath.string(), result)) {
        std::cerr << "Failed to save result image: " << outputPath.string() << '\n';
        return 1;
    }

    std::cout << "Complete round hole count: " << holes.size() << '\n'
              << "Result image: " << outputPath.string() << '\n';

    const bool showWindow = argc < 4 || std::string(argv[3]) != "--no-display";
    if (showWindow) {
        cv::imshow("Complete round hole count", result);
        cv::waitKey(0);
    }
    return 0;
}
