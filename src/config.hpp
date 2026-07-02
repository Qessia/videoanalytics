#pragma once

#include <string>
#include <vector>

namespace va {

struct Source {
    std::string port;       // ZeroMQ endpoint the source binds to (PUB)
    std::string path;       // video file / stream path
    std::string meanframe;  // path to the PSNR reference frame (.jpg)
};

struct Models {
    std::string fire;
    std::string forklift;
};

// Application configuration, loaded from config.json.
struct Config {
    std::vector<Source> sources;
    std::vector<std::string> workers;  // ZeroMQ endpoints workers bind to (PULL)
    Models models;
    std::string gui;                   // ZeroMQ endpoint the GUI binds to (PULL)
    int psnr_threshold = 25;
};

// Load configuration from a JSON file. Throws std::runtime_error on failure.
Config load_config(const std::string& path);

// Access the process-wide configuration, loading it on first use.
const Config& config(const std::string& path = "./config.json");

}  // namespace va
