#include "gui.hpp"

#include <cstdio>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <opencv2/opencv.hpp>
#include <zmq.hpp>

#include "config.hpp"
#include "message.hpp"

namespace va {

namespace {

// Assembles the source frames into a single canvas laid out on a grid.
class Canvas {
public:
    Canvas() {
        canvas_ = cv::Mat(height_, width_, CV_8UC3, cv::Scalar(40, 40, 40));
    }

    const cv::Mat& canvas() const { return canvas_; }

    void update_cell(int n, const cv::Mat& img) {
        int col = n % grid_w_;
        int row = n / grid_w_;
        int w_pix = width_ / grid_w_;
        int h_pix = height_ / grid_h_;

        int w_start = col * w_pix;
        int h_start = row * h_pix;
        if (h_start + h_pix > height_ || w_start + w_pix > width_) {
            return;
        }

        cv::Mat resized;
        cv::resize(img, resized, cv::Size(w_pix, h_pix), 0, 0, cv::INTER_CUBIC);
        resized.copyTo(
            canvas_(cv::Rect(w_start, h_start, w_pix, h_pix)));
    }

private:
    int width_ = 1920;
    int height_ = 1080;
    int grid_w_ = 2;
    int grid_h_ = 2;
    cv::Mat canvas_;
};

}  // namespace

void run_gui() {
    const Config& cfg = config();

    zmq::context_t context(1);
    zmq::socket_t puller(context, zmq::socket_type::pull);
    puller.bind(cfg.gui);
    std::printf("GUI\n");

    Canvas gui;

    while (true) {
        zmq::message_t addr_msg;
        zmq::message_t img_msg;
        zmq::message_t dets_msg;
        zmq::message_t psnr_msg;
        if (!puller.recv(addr_msg, zmq::recv_flags::none)) continue;
        if (!puller.recv(img_msg, zmq::recv_flags::none)) continue;
        if (!puller.recv(dets_msg, zmq::recv_flags::none)) continue;
        if (!puller.recv(psnr_msg, zmq::recv_flags::none)) continue;

        int addr = decode_address(to_string(addr_msg));
        std::string psnr = to_string(psnr_msg);

        std::vector<uchar> buf(
            static_cast<const uchar*>(img_msg.data()),
            static_cast<const uchar*>(img_msg.data()) + img_msg.size());
        cv::Mat img = cv::imdecode(buf, cv::IMREAD_COLOR);
        if (img.empty()) {
            continue;
        }

        bool is_fire = false;
        try {
            nlohmann::json dets = nlohmann::json::parse(to_string(dets_msg));
            for (const auto& d : dets) {
                int x1 = static_cast<int>(d.at("box").at("x1").get<double>());
                int y1 = static_cast<int>(d.at("box").at("y1").get<double>());
                int x2 = static_cast<int>(d.at("box").at("x2").get<double>());
                int y2 = static_cast<int>(d.at("box").at("y2").get<double>());
                cv::rectangle(img, cv::Point(x1, y1), cv::Point(x2, y2),
                              cv::Scalar(255, 0, 0), 2);
                std::string name = d.value("name", std::string{});
                if (name == "fire") {
                    is_fire = true;
                }
                cv::putText(img, name, cv::Point(x1, y1 - 5),
                            cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(255, 0, 0), 2,
                            cv::LINE_AA);
            }
        } catch (const nlohmann::json::exception& e) {
            std::fprintf(stderr, "gui: bad detections json: %s\n", e.what());
        }

        cv::putText(img, "PSNR: " + psnr, cv::Point(50, 50),
                    cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2,
                    cv::LINE_AA);

        int psnr_val = 0;
        try {
            psnr_val = std::stoi(psnr);
        } catch (...) {
            psnr_val = 0;
        }
        if (psnr_val <= cfg.psnr_threshold) {
            cv::putText(img, "WARNING!", cv::Point(250, 50),
                        cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 0, 255), 4,
                        cv::LINE_AA);
        }
        if (is_fire) {
            cv::putText(img, "FIRE!", cv::Point(450, 50),
                        cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 0, 255), 4,
                        cv::LINE_AA);
        }

        gui.update_cell(addr, img);
        cv::imshow("Image", gui.canvas());
        if ((cv::waitKey(10) & 0xFF) == 27) {
            cv::destroyAllWindows();
            break;
        }
    }
}

}  // namespace va
