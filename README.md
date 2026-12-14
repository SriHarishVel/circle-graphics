# Problem 1 — Circle Rasterization (C++ / OpenGL / GLUT)

## Overview
This project extends the provided Visual Studio C++ OpenGL/GLUT starter framework to implement **Problem 1: Circle Rasterization** on a 20 × 20 grid of points.

## Controls
- **Left Mouse Button Down**: Sets the exact (unsnapped) circle center and clears any previous rasterization result.
- **Left Mouse Drag**: Dynamically updates and previews the circle radius.
- **Left Mouse Button Up**: Finalizes the circle, highlights the grid points that best represent its circumference in **blue**, draws the original circle in **thick blue**, and draws the **inner** and **outer** bounding circles in **thin red**.
- **ESC**: Exits the application.

## Implementation & Architecture
- **Existing Framework Preserved**: Built directly inside the supplied `Assignment.sln` / `Assignment.vcxproj` using `Canvas` and `MyCanvas`.
- **Mouse Drag Support (`Canvas.h` / `Canvas.cpp`)**: Added `virtual void onMouseMotion(int x, int y) = 0;` and registered GLUT's `glutMotionFunc` callback so mouse dragging updates the circle radius in real time. Added `drawCircleFloat(...)` to render circles with floating-point center and radius precision without breaking the original `drawCircle(...)` helper.
- **Coordinate Separation (`MyCanvas.h` / `MyCanvas.cpp`)**:
  - **Logical Grid Space**: Each of the 400 grid points is stored in `std::vector<GridPoint>` with logical coordinates `(col, row)` in `[0, 19] × [0, 19]`.
  - **Canvas Pixel Space**: `canvasToGrid` and `gridToCanvas` convert between pixel coordinates and floating-point logical grid coordinates without snapping the circle center to grid points.
- **Circle Rasterization Algorithm**:
  - For each grid point $(x_i, y_i)$, compute the Euclidean distance $d_i$ to the user-specified circle center $(c_x, c_y)$:
    $$d_i = \sqrt{(x_i - c_x)^2 + (y_i - c_y)^2}$$
  - Compute the radial error $|d_i - r|$, where $r$ is the user-specified radius in grid units.
  - A grid point is highlighted in blue if $|d_i - r| \le \text{RASTER\_TOLERANCE}$ (`0.5` grid units, i.e., half the distance between adjacent grid points).
- **Inner and Outer Bounding Circles**:
  - Over all selected blue grid points, compute:
    - $r_{\text{inner}} = \min(d_i)$
    - $r_{\text{outer}} = \max(d_i)$
  - Both bounding circles share the original center $(c_x, c_y)$ and are drawn with thin red lines (`1.0f` width), while the original circle is drawn with a thick blue line (`3.0f` width). OpenGL's previous `GL_LINE_WIDTH` is saved and restored after rendering.
- **Edge Cases Handled**:
  - Zero-radius clicks (`r <= 1e-4`) reset cleanly without crashing.
  - Empty selections (e.g., circle drawn outside the grid or tiny radius between points) skip drawing inner/outer bounds safely.
  - Zero window dimension during layout is guarded against division by zero.

## Modified Files
- `Assignment/Canvas.h` & `Assignment/Canvas.cpp`: Added `onMouseMotion` pure virtual event + `glutMotionFunc` registration, and `drawCircleFloat` for floating-point circle rendering.
- `Assignment/MyCanvas.h` & `Assignment/MyCanvas.cpp`: Implemented the 20 × 20 grid, logical/canvas coordinate conversions, mouse drag interaction, circle rasterization, inner/outer circle computation, and state-safe OpenGL rendering.
- `README.md`: Documentation of design, algorithm, controls, and build instructions.

## How to Build and Run (Windows / Visual Studio)
1. Open `Assignment.sln` in Visual Studio (VS 2013 with toolset `v120`, or a newer Visual Studio after retargeting the project when prompted).
2. Select **Debug | Win32** or **Release | Win32** (must be **Win32** to match the supplied 32-bit `glut32.lib` and `glut32.dll`).
3. Build the solution (**Build → Build Solution** or `Ctrl+Shift+B`).
4. Ensure `glut32.dll` is in the executable directory or `Assignment/` working directory (already located next to `Assignment.vcxproj`), then run via **Debug → Start Without Debugging** (`Ctrl+F5`).
