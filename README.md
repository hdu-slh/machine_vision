# Machine Vision

This repository contains seven C++ and OpenCV image-processing exercises across two labs. Each exercise has a Visual Studio solution and project under its own directory.

## Experiments

| Experiment | Task | Method | Sample result |
| --- | --- | --- | --- |
| [lab1_1](lab1/lab1_1/) | Count paper clips | Thresholding and connected-component statistics | 13 paper clips |
| [lab1_2](lab1/lab1_2/) | Count coins | Gaussian blur, Otsu thresholding, and connected-component statistics | 10 coins |
| [lab1_3](lab1/lab1_3/) | Count complete round holes | Inverse Otsu thresholding and connected-component filtering by area and shape | 4 holes |
| [lab2_1](lab2/lab2_1/) | Detect workpiece edges and outer lines | Canny edge detection and probabilistic Hough transform | Canny edge map and two outer lines |
| [lab2_2](lab2/lab2_2/) | Detect selected workpiece edges | Canny edge detection, probabilistic Hough transform, and line filtering | Five annotated edge segments |
| [lab2_3](lab2/lab2_3/) | Rectify a tilted square image | Boundary detection, affine and perspective transforms | Two corrected 628×628 images |
| [lab2_4](lab2/lab2_4/) | Separate and rectify a book | HSV segmentation, polygon mask, affine and perspective transforms | Two corrected 960×1280 images |

The input images and sample output images are stored in the corresponding lab folder. The source code is in each experiment's project directory. See [Lab 1](lab1/README.md) and [Lab 2](lab2/README.md) for detailed instructions.

## Requirements

- Visual Studio with the C++ desktop development workload and support for `.slnx` solutions and the `v145` toolset
- OpenCV 5.0.0 for x64

The supplied OpenCV property sheets currently point to `E:\programs\OpenCV_500\opencv`. If OpenCV is installed elsewhere, update `Opencv5.0.0.props` and `Opencv5.0.0d.props` in the corresponding project directory. Add the OpenCV `build\x64\vc16\bin` directory to `PATH` so the executable can load the OpenCV DLL.

## Build and run

Open an experiment's `.slnx` file, select `Debug | x64`, and build the solution. The default input image is found automatically when the executable is run from the project tree.

Each executable accepts an optional input image path and output image path. The examples below use PowerShell from the directory containing the built executable.

```powershell
.\lab1_1.exe "path\to\paperclips.jpg" "path\to\paperclips_result.jpg"
.\lab1_2.exe "path\to\coins.jpg" "path\to\coins_result.jpg" --no-display
.\lab1_3.exe "path\to\part.jpg" "path\to\holes_result.jpg" --no-display
.\lab2_1.exe "path\to\workpiece.jpg" "path\to\edges.jpg" 35 100 --no-display
.\lab2_2.exe "path\to\workpiece.jpg" "path\to\lines.jpg" --no-display
.\lab2_3.exe "path\to\tilted_image.jpg" "path\to\corrected.jpg" --no-display
.\lab2_4.exe "path\to\book.jpg" "path\to\corrected.jpg" --no-display
```

`lab2_1` accepts Canny low and high thresholds before `--no-display`. The correction programs generate separate files with `_affine` and `_perspective` suffixes. Both outputs retain the input image dimensions; affine correction cannot fully remove perspective distortion.

The filtering thresholds are tuned for the included sample images and may need adjustment for other image sizes or lighting conditions.
