# videoanalytics

This project is about videosources emergency detection made with ZeroMQ infrastructure

## Used technologies
- ZeroMQ
- YOLOv8
- PSNR
- OpenCV
- Multiprocessing & Threading

## Project structure
```
videoanalytics/
├── run.py            # Entry point: spawns broker, workers, cameras and GUI processes
├── broker.py         # ZeroMQ router: subscribes to cameras, fans frames out to workers
├── cameras/
│   └── cam.py        # Reads videosources and publishes encoded frames over ZeroMQ
├── workers/
│   └── worker.py     # Runs YOLO detection + PSNR per frame, pushes results to the GUI
├── gui.py            # Pulls results, draws detections/warnings on a grid canvas
├── config.py         # Loads config.json into a global `config` dict
├── config.json       # Sources, workers, models, GUI address and PSNR threshold
├── psnr.py           # CLI tool to generate meanframes for PSNR ("normal" reference)
├── colors.py         # Standalone helper to inspect a video's color distribution
├── requirements.txt  # Python dependencies
├── models/           # YOLO model weights (download separately, see Preparations)
├── videos/           # Test videos and their meanframes (download separately)
└── media/            # Demo assets used in this README
```

### Data flow
```
cameras/cam.py  ──(PUB frames)──▶  broker.py  ──(PUSH frame)──▶  workers/worker.py
                                                                      │
                                                  (PUSH detections + PSNR)
                                                                      ▼
                                                                   gui.py
```
- **cameras/cam.py** runs one process per source, encodes frames as JPEG and publishes them.
- **broker.py** routes each frame to the worker matching its source id.
- **workers/worker.py** runs the fire and forklift YOLO models plus a PSNR check against the source meanframe, then forwards the annotated data.
- **gui.py** renders every source in a grid, overlaying detections and `WARNING!`/`FIRE!` alerts.

## Prerequisites

- Torch with CUDA
- Python3.12

## Preparations

- `pip install -r requirements.txt`
- Download all necessary files from [Google Drive](https://drive.google.com/drive/u/0/folders/1OI_XtRNcwbm-JvojeKGR_x1SE1GuonQq) :
 - (optional) place test videos & meanframes to `./videos` folder
 - place YOLO models to `./models` folder
- set up `config.json` with actual files locations, ip addresses & ports, psnr threshold

Notes:
> meanframes must have same resolution as original videos, '.jpg' hardcoded <BR>
> meanframes were created on "normal" parts of videos with `psnr.py`

## Meanframes for PSNR on custom videos
Create meanframes for PSNR function:
- Prepare "normal" videofragment (not containing emergency situations) in video editor
- Use `psnr.py`:
    - `python psnr.py <videopath>`
- Meanframe will be created in same directory with same filename in '.jpg' format

## Usage
After you've set up config.json, just:
```bash
python run.py
```
`Ctrl+C` to stop

## TODOs
- create meanframes automatically
- train models on another datasets
- add resolution to config
- Ctrl+C handler
- Auto scale processes
- Test on realtime videosources

## Example
![example](./media/example_videoanalytics.gif)