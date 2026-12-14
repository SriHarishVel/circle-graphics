# Circle Graphics

A C++ application built using OpenGL and GLUT for circle rasterization and interactive point selection.

## Features

### Circle Rasterization (Problem 1)

- Displays a 20 × 20 grid of gray points.
- Draws circles using mouse interaction.
- Highlights grid points representing the circumference.
- Draws the original circle in thick blue.
- Draws inner and outer circles in thin red.
- Clears previous results when a new circle is drawn.

### Grid Point Selection (Problem 2)

- Displays a 20 × 20 grid.
- Selects points by clicking.
- Deselects points by clicking again.
- Highlights selected points in blue.

## Not Implemented

- Best-fit circle calculation.
- Rendering the best-fit circle.
- `G` key for circle calculation.
- `C` key for resetting selected points.
- Validation for insufficient selected points.
- Optional best-fit ellipse functionality.

## Controls

| Action              | Function                     |
| ------------------- | ---------------------------- |
| `1`                 | Circle Rasterization mode    |
| `2`                 | Grid Point Selection mode    |
| Left-click and drag | Draw a circle                |
| Left-click          | Select/deselect a grid point |
| `ESC`               | Exit application             |

## Technologies

- C++
- OpenGL
- GLUT
- Visual Studio

## Build and Run

1. Open `Assignment.sln` in Visual Studio.
2. Select the Win32 platform.
3. Build the project.
4. Ensure `glut32.dll` is in the same folder as the executable.
5. Run `Assignment.exe`.

## Project Status

Problem 1 is complete. Problem 2 currently supports point selection and deselection. Best-fit circle functionality is not yet implemented.
