#include "worker.hpp"

#include <cmath>
#include <cstdio>
#include <future>
#include <vector>

#include <opencv2/opencv.hpp>
#include <zmq.hpp>

#include "config.hpp"
#include "detector.hpp"
#include "message.hpp"
#include "psnr.hpp"

namespace va {

void worker_process(const std::string& pull_addr,
                    const std::string& push_addr) {
    const Config& cfg = config();

    // Default class names for the shipped models. Adjust to match the labels of
    // your exported ONNX models if they differ.
    YoloDetector forklift_model(cfg.models.forklift, {"forklift"});
    YoloDetector fire_model(cfg.models.fire, {"fire"});

    zmq::context_t context(1);
    zmq::socket_t puller(context, zmq::socket_type::pull);
    puller.bind(pull_addr);

    zmq::socket_t pusher(context, zmq::socket_type::push);
    pusher.connect(push_addr);

    while (true) {
        zmq::message_t address;
        zmq::message_t contents;
        if (!puller.recv(address, zmq::recv_flags::none)) {
            continue;
        }
        if (!puller.recv(contents, zmq::recv_flags::none)) {
            continue;
        }

        std::string addr_str = to_string(address);
        int source_id = decode_address(addr_str);

        std::vector<uchar> buf(
            static_cast<const uchar*>(contents.data()),
            static_cast<const uchar*>(contents.data()) + contents.size());
        cv::Mat frame = cv::imdecode(buf, cv::IMREAD_COLOR);
        if (frame.empty()) {
            continue;
        }

        cv::Mat meanframe;
        if (source_id >= 0 && source_id < static_cast<int>(cfg.sources.size())) {
            meanframe = cv::imread(cfg.sources[source_id].meanframe);
        }

        // Run the two detectors and PSNR concurrently, mirroring the original
        // threaded worker.
        auto f_forklift = std::async(std::launch::async, [&] {
            return forklift_model.detect(frame);
        });
        auto f_fire = std::async(std::launch::async, [&] {
            return fire_model.detect(frame);
        });
        auto f_psnr = std::async(std::launch::async, [&] {
            return meanframe.empty() ? 0.0 : psnr(meanframe, frame);
        });

        std::vector<Detection> dets = f_forklift.get();
        std::vector<Detection> fire = f_fire.get();
        double res_psnr = f_psnr.get();
        dets.insert(dets.end(), fire.begin(), fire.end());

        std::string dets_json = detections_to_json(dets);
        std::string psnr_str = std::to_string(static_cast<long>(std::lround(res_psnr)));

        std::printf("PSNR %d %f\n", source_id, res_psnr);

        pusher.send(zmq::buffer(addr_str), zmq::send_flags::sndmore);
        pusher.send(contents, zmq::send_flags::sndmore);
        pusher.send(zmq::buffer(dets_json), zmq::send_flags::sndmore);
        pusher.send(zmq::buffer(psnr_str), zmq::send_flags::none);
    }
}

std::vector<std::thread> run_workers() {
    const Config& cfg = config();
    std::vector<std::thread> threads;
    for (const auto& worker : cfg.workers) {
        threads.emplace_back(worker_process, worker, cfg.gui);
    }
    return threads;
}

}  // namespace va
