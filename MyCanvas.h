#ifndef MyCanvas_h
#define MyCanvas_h

#include <vector>
#include "Canvas.h"

//! Active application mode so Problem 1 and Problem 2 share the canvas without interfering.
enum AppMode
{
    MODE_PROBLEM1_RASTERIZE = 1,
    MODE_PROBLEM2_BEST_FIT = 2
};

//! Logical 2D coordinate used to pass selected points to circle-fitting handlers.
struct Point2D
{
    double x;
    double y;
};

//! Represents a single point in the 20x20 logical grid.
struct GridPoint
{
    int row;
    int col;
    double gridX;     // Logical X position in grid space
    double gridY;     // Logical Y position in grid space
    bool isSelected;  // true = highlighted blue, false = default gray
};

class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    void initializeGrid();
    void setMode(AppMode mode);
    void updateWindowTitle();

    // Problem 1 helpers (Circle Rasterization)
    void resetCircleState();
    void rasterizeCircle();
    void handleProblem1MouseButton(int button, int state, int x, int y);

    // Problem 2 helpers (Phase 1: Point Selection)
    int findNearestGridPointIndex(int px, int py) const;
    void toggleGridPointSelection(int index);
    void rebuildSelectedPoints();
    void clearProblem2Selection();
    void handleProblem2MouseButton(int button, int state, int x, int y);

    // Coordinate and geometry helpers
    double getGridSpacing() const;
    void getGridOrigin(double& originX, double& originY) const;
    void canvasToGrid(int px, int py, double& gx, double& gy) const;
    void gridToCanvas(double gx, double gy, GLfloat& px, GLfloat& py) const;
    double computeDistance(double x1, double y1, double x2, double y2) const;

    std::vector<GridPoint> _gridPoints;
    AppMode _mode;
    bool _titleInitialized;

    // Problem 1 state
    bool _isDragging;
    bool _hasCompletedCircle;
    bool _hasBounds;

    // Circle geometry stored in floating-point logical grid space (never snapped).
    double _centerX;
    double _centerY;
    double _radius;
    double _innerRadius;
    double _outerRadius;

    // Problem 2 state (Phase 1)
    std::vector<Point2D> _selectedPoints;
};

#endif // MyCanvas_h
