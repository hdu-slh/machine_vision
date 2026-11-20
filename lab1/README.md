# Machine Vision Lab 1

This folder contains three C++ and OpenCV image-processing exercises. Each exercise has a Visual Studio solution and project under its own directory.

## Experiments

| Experiment | Task | Method | Sample result |
| --- | --- | --- | ---: |
| `lab1_1` | Count paper clips | Thresholding and connected-component statistics | 13 paper clips |
| `lab1_2` | Count coins | Gaussian blur, Otsu thresholding, and connected-component statistics | 10 coins |
| `lab1_3` | Count complete round holes | Inverse Otsu thresholding and connected-component filtering by area and shape | 4 holes |

The input images and sample annotated output images are stored in this folder. The source code is in each experiment's project directory.

## Requirements

- Visual Studio with the C++ desktop development workload
- OpenCV 5.0.0 for x64

The supplied OpenCV property sheets currently point to `E:\programs\OpenCV_500\opencv`. If OpenCV is installed elsewhere, update `Opencv5.0.0.props` and `Opencv5.0.0d.props` in the corresponding project directory.

## Build and run

Open one of the `.slnx` files in `lab1_1`, `lab1_2`, or `lab1_3`, select `Debug | x64`, and build the solution. The default input image is found automatically when the executable is run from the project tree.

Each executable accepts an optional input image path and output image path. The coin and round-hole programs also accept `--no-display` as the third argument to save the result without opening a window.

```powershell
lab1_1.exe "path\to\paperclips.jpg" "path\to\paperclips_result.jpg"
lab1_2.exe "path\to\coins.jpg" "path\to\coins_result.jpg" --no-display
lab1_3.exe "path\to\part.jpg" "path\to\holes_result.jpg" --no-display
```

The filtering thresholds are tuned for the included sample images and may need adjustment for other image sizes or lighting conditions.
