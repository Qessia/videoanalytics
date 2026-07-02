#pragma once

#include <string>
#include <thread>
#include <vector>

namespace va {

// Runs a single worker: pulls frames from pull_addr, runs the fire/forklift
// detectors and PSNR, then forwards [address, jpeg, detections_json, psnr] to
// push_addr. Blocks until the process is terminated.
void worker_process(const std::string& pull_addr, const std::string& push_addr);

// Spawns one worker thread per configured worker endpoint (all pushing to the
// GUI endpoint). Returns the spawned threads so the caller can join them.
std::vector<std::thread> run_workers();

}  // namespace va
