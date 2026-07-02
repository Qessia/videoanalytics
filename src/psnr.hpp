#pragma once

#include <string>

#include <opencv2/opencv.hpp>

namespace va {

// Peak signal-to-noise ratio between two same-size 8-bit images (in dB).
// Returns a large finite value when the images are identical.
double psnr(const cv::Mat& reference, const cv::Mat& image);

// Builds the mean frame of a "normal" video (no emergency) and writes it as a
// JPEG. Mirrors the reference-frame generation of the original psnr.py tool.
// Returns true on success.
bool build_meanframe(const std::string& video_path,
                     const std::string& meanframe_path);

// CLI entry point for the meanframe tool: `videoanalytics psnr <videopath>`.
int psnr_tool_main(int argc, char** argv);

}  // namespace va
