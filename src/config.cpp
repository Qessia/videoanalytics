#include "config.hpp"

#include <fstream>
#include <mutex>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace va {

Config load_config(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) {
        throw std::runtime_error("Unable to open config file: " + path);
    }

    nlohmann::json j;
    f >> j;

    Config cfg;

    for (const auto& s : j.at("sources")) {
        Source src;
        src.port = s.at("port").get<std::string>();
        src.path = s.value("path", std::string{});
        src.meanframe = s.value("meanframe", std::string{});
        cfg.sources.push_back(std::move(src));
    }

    for (const auto& w : j.at("workers")) {
        cfg.workers.push_back(w.get<std::string>());
    }

    const auto& models = j.at("models");
    cfg.models.fire = models.value("fire", std::string{});
    cfg.models.forklift = models.value("forklift", std::string{});

    cfg.gui = j.at("gui").get<std::string>();
    cfg.psnr_threshold = j.value("psnr_threshold", 25);

    return cfg;
}

const Config& config(const std::string& path) {
    static Config cfg = load_config(path);
    return cfg;
}

}  // namespace va
