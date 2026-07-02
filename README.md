# videoanalytics

This project is about videosources emergency detection made with ZeroMQ infrastructure.

This is the C++ port of the project (originally written in Python). The
architecture is unchanged: `cameras -> broker -> workers -> gui`, all connected
over ZeroMQ.

## Used technologies
- ZeroMQ (libzmq / cppzmq)
- YOLOv8 (via OpenCV DNN, ONNX models)
- PSNR
- OpenCV
- C++17 threads

## Architecture

```
cameras (PUB) --> broker (SUB -> PUSH) --> workers (PULL -> PUSH) --> gui (PULL)
```

- **cameras** – one thread per source reads a video and publishes JPEG frames
  tagged with a 2-byte source id.
- **broker** – subscribes to every source and routes each frame to the worker
  whose index matches the source id.
- **workers** – decode the frame, run the fire and forklift detectors plus PSNR
  concurrently, and forward `[address, jpeg, detections_json, psnr]`.
- **gui** – renders the latest annotated frame of every source on a grid with
  bounding boxes and `WARNING` / `FIRE` overlays.

## Prerequisites

- A C++17 compiler
- CMake >= 3.16
- OpenCV 4 (with the `dnn` module)
- ZeroMQ (`libzmq`) and the `cppzmq` header (`zmq.hpp`)
- nlohmann/json

On Debian/Ubuntu:

```bash
sudo apt-get install -y build-essential cmake libzmq3-dev libopencv-dev nlohmann-json3-dev pkg-config
```

## Models

The original project shipped Ultralytics PyTorch checkpoints (`.pt`). The C++
port runs the exported ONNX versions through OpenCV's DNN module. Export them
once with Ultralytics:

```bash
yolo export model=forklift_8s.pt format=onnx
yolo export model=fire.pt format=onnx
```

Place the resulting `.onnx` files under `./models` and point `config.json` at
them. Class names default to `forklift` and `fire`; adjust them in
`src/worker.cpp` if your models use different labels.

## Preparations

- Download the necessary media/models and place test videos & meanframes in
  `./videos` and YOLO ONNX models in `./models`.
- Set up `config.json` with actual file locations, ip addresses & ports, and the
  psnr threshold.

Notes:
> meanframes must have the same resolution as the original videos, '.jpg' hardcoded <BR>
> meanframes are created on "normal" parts of videos with the `psnr` subcommand

## Build

```bash
mkdir -p build && cd build
cmake ..
make -j
```

This produces a single `videoanalytics` executable.

## Usage

Run the full pipeline (broker + workers + cameras + gui):

```bash
./build/videoanalytics
```

`ESC` (in the GUI window) to stop.

Individual components can also be launched separately:

```bash
./build/videoanalytics broker
./build/videoanalytics workers
./build/videoanalytics cameras
./build/videoanalytics gui
```

## Meanframes for PSNR on custom videos
Create meanframes for the PSNR function:
- Prepare a "normal" video fragment (not containing emergency situations).
- Run the meanframe tool:
    - `./build/videoanalytics psnr <videopath>`
- The meanframe is created in the same directory with the same filename in
  '.jpg' format.

## TODOs
- create meanframes automatically
- train models on another datasets
- add resolution to config
- Ctrl+C handler
- Auto scale processes/threads
- Test on realtime videosources

## Example
![example](./media/example_videoanalytics.gif)
