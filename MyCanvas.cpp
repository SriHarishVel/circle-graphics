#include "MyCanvas.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>

namespace
{
    // Grid configuration: 20 x 20 = 400 evenly spaced points.
    const int GRID_ROWS = 20;
    const int GRID_COLS = 20;

    // Problem 1 tolerance in logical grid units (1.0 = distance between adjacent grid points).
    // A point is highlighted if |distance - radius| <= RASTER_TOLERANCE.
    const double RASTER_TOLERANCE = 0.5;

    // Minimum radius (in grid units) treated as a valid drawn circle.
    const double MIN_CIRCLE_RADIUS = 1e-4;

    // Problem 2 click threshold in logical grid units (< 0.5 avoids ambiguity between neighbors).
    const double CLICK_SELECTION_THRESHOLD = 0.4;

    // OpenGL line widths for preview, original circle, and inner/outer bounding circles.
    const GLfloat PREVIEW_LINE_WIDTH = 2.0f;
    const GLfloat ORIGINAL_CIRCLE_LINE_WIDTH = 3.0f;
    const GLfloat BOUND_CIRCLE_LINE_WIDTH = 1.0f;

    // RGB colors (0-255).
    const GLubyte GRAY_R = 160;
    const GLubyte GRAY_G = 160;
    const GLubyte GRAY_B = 160;

    const GLubyte SELECTED_POINT_R = 0;
    const GLubyte SELECTED_POINT_G = 0;
    const GLubyte SELECTED_POINT_B = 255;

    const GLubyte ORIGINAL_CIRCLE_R = 0;
    const GLubyte ORIGINAL_CIRCLE_G = 0;
    const GLubyte ORIGINAL_CIRCLE_B = 180;

    const GLubyte BOUND_CIRCLE_R = 255;
    const GLubyte BOUND_CIRCLE_G = 0;
    const GLubyte BOUND_CIRCLE_B = 0;
}

MyCanvas::MyCanvas()
: _mode(MODE_PROBLEM2_BEST_FIT)
, _titleInitialized(false)
, _isDragging(false)
, _hasCompletedCircle(false)
, _hasBounds(false)
, _centerX(0.0)
, _centerY(0.0)
, _radius(0.0)
, _innerRadius(0.0)
, _outerRadius(0.0)
{
    initializeGrid();
    std::cout << "Controls: [1] Problem 1 (Circle Rasterization) | [2] Problem 2 (Grid Point Selection)" << std::endl;
    std::cout << "Problem 2: Click grid points to select/deselect | [ESC] Exit" << std::endl;
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::initializeGrid()
{
    _gridPoints.clear();
    _gridPoints.reserve(GRID_ROWS * GRID_COLS);

    for (int row = 0; row < GRID_ROWS; ++row) {
        for (int col = 0; col < GRID_COLS; ++col) {
            GridPoint pt;
            pt.row = row;
            pt.col = col;
            pt.gridX = static_cast<double>(col);
            pt.gridY = static_cast<double>(row);
            pt.isSelected = false;
            _gridPoints.push_back(pt);
        }
    }
}

void MyCanvas::resetCircleState()
{
    for (std::size_t i = 0; i < _gridPoints.size(); ++i) {
        _gridPoints[i].isSelected = false;
    }

    _isDragging = false;
    _hasCompletedCircle = false;
    _hasBounds = false;
    _radius = 0.0;
    _innerRadius = 0.0;
    _outerRadius = 0.0;
}

void MyCanvas::updateWindowTitle()
{
    if (_mode == MODE_PROBLEM1_RASTERIZE) {
        glutSetWindowTitle("C++ Coding Challenge - Problem 1: Circle Rasterization [Press 2 for Problem 2]");
    } else {
        glutSetWindowTitle("C++ Coding Challenge - Problem 2: Best-Fit Circle [Press 1 for Problem 1]");
    }
}

void MyCanvas::setMode(AppMode mode)
{
    if (_mode == mode) {
        return;
    }

    _mode = mode;
    resetCircleState();
    clearProblem2Selection();
    updateWindowTitle();

    if (_mode == MODE_PROBLEM1_RASTERIZE) {
        std::cout << "Switched to Problem 1: Circle Rasterization (drag with left mouse button)." << std::endl;
    } else {
        std::cout << "Switched to Problem 2: Best-Fit Circle (click points to select/deselect)." << std::endl;
    }

    refresh();
}

double MyCanvas::getGridSpacing() const
{
    GLuint minDim = (_width < _height) ? _width : _height;
    if (minDim == 0) {
        return 1.0;
    }

    // Leave roughly one grid step of margin on each side so edge dots and outer circles stay visible.
    return static_cast<double>(minDim) / static_cast<double>(GRID_COLS + 1);
}

void MyCanvas::getGridOrigin(double& originX, double& originY) const
{
    double spacing = getGridSpacing();
    double gridWidth = static_cast<double>(GRID_COLS - 1) * spacing;
    double gridHeight = static_cast<double>(GRID_ROWS - 1) * spacing;

    originX = (static_cast<double>(_width) - gridWidth) * 0.5;
    originY = (static_cast<double>(_height) - gridHeight) * 0.5;
}

void MyCanvas::canvasToGrid(int px, int py, double& gx, double& gy) const
{
    double originX = 0.0;
    double originY = 0.0;
    getGridOrigin(originX, originY);
    double spacing = getGridSpacing();

    // Preserve exact floating-point coordinates without snapping to integer grid indices.
    gx = (static_cast<double>(px) - originX) / spacing;
    gy = (static_cast<double>(py) - originY) / spacing;
}

void MyCanvas::gridToCanvas(double gx, double gy, GLfloat& px, GLfloat& py) const
{
    double originX = 0.0;
    double originY = 0.0;
    getGridOrigin(originX, originY);
    double spacing = getGridSpacing();

    px = static_cast<GLfloat>(originX + gx * spacing);
    py = static_cast<GLfloat>(originY + gy * spacing);
}

double MyCanvas::computeDistance(double x1, double y1, double x2, double y2) const
{
    double dx = x2 - x1;
    double dy = y2 - y1;
    return std::sqrt(dx * dx + dy * dy);
}

void MyCanvas::rasterizeCircle()
{
    _hasBounds = false;
    if (_radius <= MIN_CIRCLE_RADIUS) {
        return;
    }

    double minDist = (std::numeric_limits<double>::max)();
    double maxDist = 0.0;
    bool anySelected = false;

    for (size_t i = 0; i < _gridPoints.size(); ++i) {
        double dist = computeDistance(_gridPoints[i].gridX, _gridPoints[i].gridY, _centerX, _centerY);
        double radialError = std::abs(dist - _radius);

        if (radialError <= RASTER_TOLERANCE) {
            _gridPoints[i].isSelected = true;
            minDist = (std::min)(minDist, dist);
            maxDist = (std::max)(maxDist, dist);
            anySelected = true;
        }
    }

    if (anySelected) {
        _innerRadius = minDist;
        _outerRadius = maxDist;
        _hasBounds = true;
    }
}

void MyCanvas::display()
{
    if (!_titleInitialized) {
        updateWindowTitle();
        _titleInitialized = true;
    }

    // Clear the canvas
    clear();

    // 1. Draw all 400 grid points (gray by default, blue if selected).
    for (std::size_t i = 0; i < _gridPoints.size(); ++i) {
        GLfloat px = 0.0f;
        GLfloat py = 0.0f;
        gridToCanvas(_gridPoints[i].gridX, _gridPoints[i].gridY, px, py);

        GLint drawX = static_cast<GLint>(std::floor(px + 0.5f));
        GLint drawY = static_cast<GLint>(std::floor(py + 0.5f));

        if (_gridPoints[i].isSelected) {
            drawPoint(drawX, drawY, SELECTED_POINT_R, SELECTED_POINT_G, SELECTED_POINT_B);
        } else {
            drawPoint(drawX, drawY, GRAY_R, GRAY_G, GRAY_B);
        }
    }

    // 2. Render Problem 1 circles only when Problem 1 mode is active.
    if (_mode == MODE_PROBLEM1_RASTERIZE) {
        // Save current OpenGL line width so we can restore state after drawing circles.
        GLfloat previousLineWidth = 1.3f;
        glGetFloatv(GL_LINE_WIDTH, &previousLineWidth);

        GLfloat centerPx = 0.0f;
        GLfloat centerPy = 0.0f;
        gridToCanvas(_centerX, _centerY, centerPx, centerPy);
        double spacing = getGridSpacing();

        if (_isDragging && _radius > MIN_CIRCLE_RADIUS) {
            GLfloat radiusPx = static_cast<GLfloat>(_radius * spacing);
            glLineWidth(PREVIEW_LINE_WIDTH);
            drawCircleFloat(centerPx, centerPy, radiusPx, ORIGINAL_CIRCLE_R, ORIGINAL_CIRCLE_G, ORIGINAL_CIRCLE_B);
        } else if (_hasCompletedCircle && _radius > MIN_CIRCLE_RADIUS) {
            // Original user-specified circle in thick blue.
            GLfloat radiusPx = static_cast<GLfloat>(_radius * spacing);
            glLineWidth(ORIGINAL_CIRCLE_LINE_WIDTH);
            drawCircleFloat(centerPx, centerPy, radiusPx, ORIGINAL_CIRCLE_R, ORIGINAL_CIRCLE_G, ORIGINAL_CIRCLE_B);

            // Inner and outer bounding circles in thin red (if at least one grid point was selected).
            if (_hasBounds) {
                glLineWidth(BOUND_CIRCLE_LINE_WIDTH);
                if (_innerRadius > MIN_CIRCLE_RADIUS) {
                    GLfloat innerPx = static_cast<GLfloat>(_innerRadius * spacing);
                    drawCircleFloat(centerPx, centerPy, innerPx, BOUND_CIRCLE_R, BOUND_CIRCLE_G, BOUND_CIRCLE_B);
                }
                if (_outerRadius > MIN_CIRCLE_RADIUS) {
                    GLfloat outerPx = static_cast<GLfloat>(_outerRadius * spacing);
                    drawCircleFloat(centerPx, centerPy, outerPx, BOUND_CIRCLE_R, BOUND_CIRCLE_G, BOUND_CIRCLE_B);
                }
            }
        }

        // Restore OpenGL line width state.
        glLineWidth(previousLineWidth);
    }

    // Make changes appear on screen
    swapBuffers();
}

int MyCanvas::findNearestGridPointIndex(int px, int py) const
{
    double clickX = 0.0;
    double clickY = 0.0;
    canvasToGrid(px, py, clickX, clickY);

    int nearestIndex = -1;
    double minDist = (std::numeric_limits<double>::max)();

    for (std::size_t i = 0; i < _gridPoints.size(); ++i) {
        double dist = computeDistance(_gridPoints[i].gridX, _gridPoints[i].gridY, clickX, clickY);
        if (dist < minDist) {
            minDist = dist;
            nearestIndex = static_cast<int>(i);
        }
    }

    if (nearestIndex >= 0 && minDist <= CLICK_SELECTION_THRESHOLD) {
        return nearestIndex;
    }

    return -1;
}

void MyCanvas::rebuildSelectedPoints()
{
    _selectedPoints.clear();

    for (std::size_t i = 0; i < _gridPoints.size(); ++i) {
        if (_gridPoints[i].isSelected) {
            Point2D pt;
            pt.x = _gridPoints[i].gridX;
            pt.y = _gridPoints[i].gridY;
            _selectedPoints.push_back(pt);
        }
    }
}

void MyCanvas::toggleGridPointSelection(int index)
{
    if (index < 0 || static_cast<std::size_t>(index) >= _gridPoints.size()) {
        return;
    }

    _gridPoints[static_cast<std::size_t>(index)].isSelected =
        !_gridPoints[static_cast<std::size_t>(index)].isSelected;

    rebuildSelectedPoints();
}

void MyCanvas::clearProblem2Selection()
{
    for (std::size_t i = 0; i < _gridPoints.size(); ++i) {
        _gridPoints[i].isSelected = false;
    }

    _selectedPoints.clear();
}

void MyCanvas::handleProblem2MouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    int index = findNearestGridPointIndex(x, y);
    if (index >= 0) {
        toggleGridPointSelection(index);
        refresh();
    }
}

void MyCanvas::handleProblem1MouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    if (state == GLUT_DOWN) {
        // Reset previous selection and circles when starting a new drag.
        resetCircleState();
        canvasToGrid(x, y, _centerX, _centerY);
        _isDragging = true;
        refresh();
    } else if (state == GLUT_UP) {
        if (!_isDragging) {
            return;
        }

        double releaseX = 0.0;
        double releaseY = 0.0;
        canvasToGrid(x, y, releaseX, releaseY);
        _radius = computeDistance(_centerX, _centerY, releaseX, releaseY);
        _isDragging = false;

        if (_radius > MIN_CIRCLE_RADIUS) {
            _hasCompletedCircle = true;
            rasterizeCircle();
        } else {
            resetCircleState();
        }

        refresh();
    }
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (_mode == MODE_PROBLEM1_RASTERIZE) {
        handleProblem1MouseButton(button, state, x, y);
    } else {
        handleProblem2MouseButton(button, state, x, y);
    }
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (_mode != MODE_PROBLEM1_RASTERIZE || !_isDragging) {
        return;
    }

    double dragX = 0.0;
    double dragY = 0.0;
    canvasToGrid(x, y, dragX, dragY);
    _radius = computeDistance(_centerX, _centerY, dragX, dragY);
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;

    switch (key) {
    case '1':
        setMode(MODE_PROBLEM1_RASTERIZE);
        break;
    case '2':
        setMode(MODE_PROBLEM2_BEST_FIT);
        break;
    case 27: // ESC
        exit(0);
        break;
    default:
        break;
    }
}
