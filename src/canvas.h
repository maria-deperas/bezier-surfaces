#pragma once
#include <QImage>
#include <QPoint>
#include <QWidget>
#include <vector>
#include "bezierpatch.h"
#include "mesh.h"
#include "rasterizer.h"

class Canvas : public QWidget {
    Q_OBJECT
public:
    explicit Canvas(QWidget* parent = nullptr);
    void setPatches(std::vector<BezierSurface> p);

public slots:
    void setResolution(int n);
    void setShowBezier(bool on) { showBezier = on; update(); }
    void setShowMesh(bool on)   { showMesh = on; update(); }
    void setShowFill(bool on)   { showFill = on; update(); }
    void setKd(int v) { kd = v / 100.0; update(); }
    void setKs(int v) { ks = v / 100.0; update(); }
    void setM(int v)  { m = v; update(); }
    void setLightZ(int z) { lightPos.z = z; update(); }

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;

private:
    std::vector<BezierSurface> patches;
    Mat3 orientation;
    QImage frame;
    QPoint lastMouse;
    QPointF project(const Vec3& p) const;
    std::vector<Mesh> meshes;   // meshes[k] = siatka patches[k]
    int resolution = 10;
    bool showBezier = true, showMesh = true, showFill = true;
    void rebuildMeshes();
    double kd = 0.5, ks = 0.5;
    int m = 20;
    Vec3 lightPos{0, 0, 300};
    Vec3 lightColor{1, 1, 1}; // I_L, domyslnie bialy
    std::vector<Vec3> objectColors{{0.3, 0.55, 1.0}, {1.0, 0.45, 0.75}};
    std::vector<double> zbuf;

    void renderFill();
    Vec3 shade(const Vec3& P, Vec3 N, const Vec3& IO) const;
};
