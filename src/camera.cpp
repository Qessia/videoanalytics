#include "camera.hpp"

#include <chrono>
#include <cstdio>
#include <thread>
#include <vector>

#include <opencv2/opencv.hpp>
#include <zmq.hpp>

#include "config.hpp"
#include "message.hpp"

namespace va {

namespace {

// Streams a single video source to a ZeroMQ PUB socket.
void start_source(int id, const Source& source) {
    zmq::context_t context(1);
    zmq::socket_t publisher(context, zmq::socket_type::pub);
    publisher.bind(source.port);

    cv::VideoCapture cap(source.path);
    if (!cap.isOpened()) {
        std::fprintf(stderr, "camera %d: unable to open %s\n", id,
                     source.path.c_str());
        return;
    }

    int count = 0;
    cv::Mat img;
    while (true) {
        bool success = cap.read(img);

        // Skip a few frames to behave more like a realtime source.
        count += 5;
        cap.set(cv::CAP_PROP_POS_FRAMES, count);
        if (!success || img.empty()) {
            break;
        }

        std::vector<uchar> buf;
        cv::imencode(".jpg", img, buf);

        std::string address = encode_address(id);
        publisher.send(zmq::buffer(address), zmq::send_flags::sndmore);
        publisher.send(zmq::buffer(buf.data(), buf.size()),
                       zmq::send_flags::none);

        // Delay to avoid skipping frames on the subscriber side.
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

}  // namespace

std::vector<std::thread> run_cameras() {
    const Config& cfg = config();
    std::vector<std::thread> threads;
    for (std::size_t id = 0; id < cfg.sources.size(); ++id) {
        threads.emplace_back(start_source, static_cast<int>(id),
                             cfg.sources[id]);
        std::printf("inited source thread\n");
    }
    return threads;
}

}  // namespace va
