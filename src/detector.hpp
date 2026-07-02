#pragma once

#include <string>
#include <vector>

#include <opencv2/opencv.hpp>

namespace va {

struct Box {
    float x1 = 0.f;
    float y1 = 0.f;
    float x2 = 0.f;
    float y2 = 0.f;
};

struct Detection {
    std::string name;
    float confidence = 0.f;
    Box box;
};

// YOLOv8 object detector backed by OpenCV's DNN module.
//
// The original project used Ultralytics' PyTorch (.pt) checkpoints. In C++ we
// run the exported ONNX models instead (export once with
// `yolo export model=forklift_8s.pt format=onnx`). The class names default to
// the label attached to the model; override them via the constructor.
class YoloDetector {
public:
    YoloDetector(const std::string& model_path,
                 std::vector<std::string> class_names,
                 float conf_threshold = 0.25f, float nms_threshold = 0.45f,
                 int input_size = 640);

    // Runs inference on a BGR image and returns the surviving detections.
    std::vector<Detection> detect(const cv::Mat& image) const;

    bool ready() const { return !net_.empty(); }

private:
    mutable cv::dnn::Net net_;
    std::vector<std::string> class_names_;
    float conf_threshold_;
    float nms_threshold_;
    int input_size_;
};

// Serialises detections to the JSON string consumed by the GUI. The layout
// matches Ultralytics' Results.tojson(): a list of
// {name, class, confidence, box:{x1,y1,x2,y2}}.
std::string detections_to_json(const std::vector<Detection>& dets);

}  // namespace va
