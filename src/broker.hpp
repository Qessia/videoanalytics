#pragma once

namespace va {

// Subscribes to every source and routes each frame to the worker whose index
// matches the frame's source id. Runs until the process is terminated.
void run_broker();

}  // namespace va
