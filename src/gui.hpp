#pragma once

namespace va {

// Displays a grid of the latest annotated frames from every source. Pulls
// [address, jpeg, detections_json, psnr] messages from the GUI endpoint and
// renders bounding boxes, PSNR, WARNING and FIRE overlays. Blocks until the
// window is closed with ESC.
void run_gui();

}  // namespace va
