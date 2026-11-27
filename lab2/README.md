# Machine Vision Lab 2

This folder contains four C++ and OpenCV image-processing exercises. Each exercise has a Visual Studio solution and project in its own directory.

## Experiments

| Experiment | Task | Method | Sample result |
| --- | --- | --- | --- |
| `lab2_1` | Detect workpiece edges and its two long outer lines | Gaussian blur, Canny edge detection, and probabilistic Hough transform | Canny edge map and two outer lines |
| `lab2_2` | Detect five selected workpiece edges | Canny edge detection, probabilistic Hough transform, and line filtering | Five annotated edge segments |
| `lab2_3` | Automatically rectify a tilted square image | Detect the image boundary, then apply affine and perspective transforms | Two corrected 628×628 images |
| `lab2_4` | Separate a book from a wooden background and rectify it | HSV blue segmentation, polygon mask, then affine and perspective transforms | Two corrected 960×1280 images |

The input images and sample result images are stored in this folder. The source code is in each experiment's project directory.

## Requirements

- Visual Studio with the C++ desktop development workload
- OpenCV 5.0.0 for x64

The supplied OpenCV property sheets currently point to `E:\programs\OpenCV_500\opencv`. If OpenCV is installed elsewhere, update `Opencv5.0.0.props` and `Opencv5.0.0d.props` in the corresponding project directory.

## Build and run

Open one of the `.slnx` files in `lab2_1`, `lab2_2`, `lab2_3`, or `lab2_4`, select `Debug | x64`, and build the solution. The default input image is found automatically when the executable is run from the project tree.

Each executable accepts an optional input image path and output image path. `lab2_1` also accepts Canny low and high thresholds; all examples below use `--no-display` to save results without opening a window.

```powershell
lab2_1.exe "path\to\workpiece.jpg" "path\to\edges.jpg" 35 100 --no-display
lab2_2.exe "path\to\workpiece.jpg" "path\to\lines.jpg" --no-display
lab2_3.exe "path\to\tilted_image.jpg" "path\to\corrected.jpg" --no-display
lab2_4.exe "path\to\book.jpg" "path\to\corrected.jpg" --no-display
```

The Canny thresholds and geometric filters are tuned for the included sample images and may need adjustment for other image sizes or lighting conditions.
