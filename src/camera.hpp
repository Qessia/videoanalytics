#pragma once

#include <thread>
#include <vector>

namespace va {

// Publishes frames from every configured video source. Each source runs in its
// own thread, binding a ZeroMQ PUB socket and emitting [address, jpeg] frames.
// Returns the spawned threads so the caller can join them.
std::vector<std::thread> run_cameras();

}  // namespace va
