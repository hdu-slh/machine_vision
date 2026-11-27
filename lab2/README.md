# Machine Vision Lab 2

This folder contains four C++ and OpenCV image-processing exercises. Each exercise has a Visual Studio solution and project in its own directory.

## Experiments

| Experiment | Task | Method | Output |
| --- | --- | --- | --- |
| `lab2_1` | Detect workpiece edges and its two long outer lines | Gaussian blur, Canny edge detection, and probabilistic Hough transform | Canny edge map and extended outer lines |
| `lab2_2` | Detect five selected workpiece edges | Canny edge detection, probabilistic Hough transform, and line filtering | Annotated outer and slot edges |
| `lab2_3` | Automatically rectify a tilted square image | Detect the image boundary, then apply affine and perspective transforms | Two corrected images, each 628×628 |
| `lab2_4` | Separate a book from a wooden background and rectify it | HSV blue segmentation, polygon mask, then affine and perspective transforms | Two corrected images, each 960×1280, with white outside the book |

The source images, example target images where provided, and generated results are included in the parent folder.

## Requirements

- Visual Studio with the C++ desktop development workload
- OpenCV 5.0.0 for x64

The supplied OpenCV property sheets point to `E:\programs\OpenCV_500\opencv`. Update `Opencv5.0.0.props` and `Opencv5.0.0d.props` in each project directory if OpenCV is installed elsewhere.

## Build and run

Open one of the `.slnx` files in `lab2_1`, `lab2_2`, `lab2_3`, or `lab2_4`, select `Debug | x64`, and build the solution. Each program accepts an optional input path and output path. The default input image is found automatically when the executable runs from the project tree.

```powershell
lab2_1.exe "path\to\workpiece.jpg" "path\to\edges.jpg" 35 100 --no-display
lab2_2.exe "path\to\workpiece.jpg" "path\to\lines.jpg" --no-display
lab2_3.exe "path\to\tilted_image.jpg" "path\to\corrected.jpg" --no-display
lab2_4.exe "path\to\book.jpg" "path\to\corrected.jpg" --no-display
```

`lab2_1` uses the third and fourth arguments for the Canny low and high thresholds; `--no-display` is an optional fifth argument. The other programs use `--no-display` as the third argument. Thresholds and geometric filters are tuned for the provided sample images.
