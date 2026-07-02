#include <cstring>
#include <thread>
#include <vector>

#include "broker.hpp"
#include "camera.hpp"
#include "config.hpp"
#include "gui.hpp"
#include "psnr.hpp"
#include "worker.hpp"

namespace {

int run_all() {
    // Force config to load (and fail fast) before spawning anything.
    va::config();

    std::thread broker(va::run_broker);
    std::vector<std::thread> workers = va::run_workers();
    std::vector<std::thread> cameras = va::run_cameras();

    // The GUI runs on the main thread and controls the lifetime of the app.
    va::run_gui();

    broker.join();
    for (auto& t : workers) t.join();
    for (auto& t : cameras) t.join();
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && std::strcmp(argv[1], "psnr") == 0) {
        return va::psnr_tool_main(argc, argv);
    }
    if (argc >= 2 && std::strcmp(argv[1], "broker") == 0) {
        va::run_broker();
        return 0;
    }
    if (argc >= 2 && std::strcmp(argv[1], "gui") == 0) {
        va::run_gui();
        return 0;
    }
    if (argc >= 2 && std::strcmp(argv[1], "workers") == 0) {
        auto workers = va::run_workers();
        for (auto& t : workers) t.join();
        return 0;
    }
    if (argc >= 2 && std::strcmp(argv[1], "cameras") == 0) {
        auto cameras = va::run_cameras();
        for (auto& t : cameras) t.join();
        return 0;
    }

    return run_all();
}
