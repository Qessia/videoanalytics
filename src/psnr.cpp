#include "psnr.hpp"

#include <cstdio>

#include <opencv2/opencv.hpp>

namespace va {

double psnr(const cv::Mat& reference, const cv::Mat& image) {
    if (reference.empty() || image.empty() ||
        reference.size() != image.size() ||
        reference.type() != image.type()) {
        return 0.0;
    }

    cv::Mat diff;
    cv::absdiff(reference, image, diff);
    diff.convertTo(diff, CV_32F);
    diff = diff.mul(diff);

    cv::Scalar s = cv::sum(diff);
    double sse = s[0] + s[1] + s[2];

    double total = static_cast<double>(reference.total()) * reference.channels();
    double mse = sse / total;
    if (mse <= 1e-10) {
        return 100.0;  // effectively identical
    }

    return 10.0 * std::log10((255.0 * 255.0) / mse);
}

bool build_meanframe(const std::string& video_path,
                     const std::string& meanframe_path) {
    cv::VideoCapture cap(video_path);
    if (!cap.isOpened()) {
        std::fprintf(stderr, "unable to open video: %s\n", video_path.c_str());
        return false;
    }

    cv::Mat img;
    cv::Mat avg;
    long frames = 0;
    while (cap.read(img)) {
        if (img.empty()) {
            break;
        }
        cv::Mat imgf;
        img.convertTo(imgf, CV_64F);
        if (avg.empty()) {
            avg = cv::Mat::zeros(imgf.size(), imgf.type());
        }
        avg += imgf;
        ++frames;
    }
    cap.release();

    if (frames == 0 || avg.empty()) {
        std::fprintf(stderr, "no frames read from: %s\n", video_path.c_str());
        return false;
    }

    avg /= static_cast<double>(frames);
    cv::Mat out;
    avg.convertTo(out, CV_8U);
    return cv::imwrite(meanframe_path, out);
}

int psnr_tool_main(int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: videoanalytics psnr <videopath>\n");
        std::printf("  creates <videopath without ext>_meanframe.jpg\n");
        return 0;
    }

    std::string video_path = argv[2];
    std::string out_path = video_path;
    auto dot = out_path.find_last_of('.');
    if (dot != std::string::npos) {
        out_path = out_path.substr(0, dot);
    }
    out_path += "_meanframe.jpg";

    if (!build_meanframe(video_path, out_path)) {
        return 1;
    }
    std::printf("meanframe written to %s\n", out_path.c_str());
    return 0;
}

}  // namespace va
