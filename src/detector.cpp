#include "detector.hpp"

#include <algorithm>
#include <cstdio>

#include <nlohmann/json.hpp>
#include <opencv2/dnn.hpp>

namespace va {

YoloDetector::YoloDetector(const std::string& model_path,
                           std::vector<std::string> class_names,
                           float conf_threshold, float nms_threshold,
                           int input_size)
    : class_names_(std::move(class_names)),
      conf_threshold_(conf_threshold),
      nms_threshold_(nms_threshold),
      input_size_(input_size) {
    try {
        net_ = cv::dnn::readNet(model_path);
        net_.setPreferableBackend(cv::dnn::DNN_BACKEND_DEFAULT);
        net_.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
    } catch (const cv::Exception& e) {
        std::fprintf(stderr, "failed to load model %s: %s\n",
                     model_path.c_str(), e.what());
    }
}

std::vector<Detection> YoloDetector::detect(const cv::Mat& image) const {
    std::vector<Detection> results;
    if (net_.empty() || image.empty()) {
        return results;
    }

    cv::Mat blob = cv::dnn::blobFromImage(
        image, 1.0 / 255.0, cv::Size(input_size_, input_size_), cv::Scalar(),
        true, false);
    net_.setInput(blob);

    std::vector<cv::Mat> outputs;
    net_.forward(outputs, net_.getUnconnectedOutLayersNames());
    if (outputs.empty()) {
        return results;
    }

    // YOLOv8 ONNX output: shape [1, 4 + num_classes, num_boxes].
    cv::Mat out = outputs[0];
    if (out.dims == 3) {
        out = out.reshape(1, out.size[1]);
    }
    cv::Mat preds = out.t();  // [num_boxes, 4 + num_classes]

    const int num_classes = preds.cols - 4;
    const float x_scale = static_cast<float>(image.cols) / input_size_;
    const float y_scale = static_cast<float>(image.rows) / input_size_;

    std::vector<int> class_ids;
    std::vector<float> confidences;
    std::vector<cv::Rect> boxes;

    for (int i = 0; i < preds.rows; ++i) {
        const float* row = preds.ptr<float>(i);
        const float* scores = row + 4;

        int class_id = 0;
        float max_score = scores[0];
        for (int c = 1; c < num_classes; ++c) {
            if (scores[c] > max_score) {
                max_score = scores[c];
                class_id = c;
            }
        }
        if (max_score < conf_threshold_) {
            continue;
        }

        float cx = row[0];
        float cy = row[1];
        float w = row[2];
        float h = row[3];
        int left = static_cast<int>((cx - w / 2.f) * x_scale);
        int top = static_cast<int>((cy - h / 2.f) * y_scale);
        int width = static_cast<int>(w * x_scale);
        int height = static_cast<int>(h * y_scale);

        class_ids.push_back(class_id);
        confidences.push_back(max_score);
        boxes.emplace_back(left, top, width, height);
    }

    std::vector<int> keep;
    cv::dnn::NMSBoxes(boxes, confidences, conf_threshold_, nms_threshold_, keep);

    for (int idx : keep) {
        Detection det;
        det.confidence = confidences[idx];
        int class_id = class_ids[idx];
        if (class_id >= 0 && class_id < static_cast<int>(class_names_.size())) {
            det.name = class_names_[class_id];
        } else {
            det.name = std::to_string(class_id);
        }
        const cv::Rect& r = boxes[idx];
        det.box.x1 = static_cast<float>(r.x);
        det.box.y1 = static_cast<float>(r.y);
        det.box.x2 = static_cast<float>(r.x + r.width);
        det.box.y2 = static_cast<float>(r.y + r.height);
        results.push_back(std::move(det));
    }

    return results;
}

std::string detections_to_json(const std::vector<Detection>& dets) {
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& d : dets) {
        nlohmann::json j;
        j["name"] = d.name;
        j["confidence"] = d.confidence;
        j["box"] = {
            {"x1", d.box.x1},
            {"y1", d.box.y1},
            {"x2", d.box.x2},
            {"y2", d.box.y2},
        };
        arr.push_back(std::move(j));
    }
    return arr.dump();
}

}  // namespace va
