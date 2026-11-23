#pragma once
#include <QImage>
#include <QPoint>
#include <QWidget>
#include <vector>
#include <QTimer>
#include <QColor>
#include "bezierpatch.h"
#include "mesh.h"
#include "rasterizer.h"

class Canvas : public QWidget {
    Q_OBJECT
public:
    explicit Canvas(QWidget* parent = nullptr);
    void setPatches(std::vector<BezierSurface> p);
    int surfaceCount() const { return int(looks.size()); }
    void setNormalMap(const QImage& img) { if (!img.isNull()) normalMap = img; update(); }
    void setLightColor(const QColor& c);
    void setSurfaceColor(int k, const QColor& c);
    void setSurfaceUseTexture(int k, bool on);
    void setSurfaceTexture(int k, const QImage& img);

public slots:
    void setResolution(int n);
    void setShowBezier(bool on) { showBezier = on; update(); }
    void setShowMesh(bool on)   { showMesh = on; update(); }
    void setShowFill(bool on)   { showFill = on; update(); }
    void setKd(int v) { kd = v / 100.0; update(); }
    void setKs(int v) { ks = v / 100.0; update(); }
    void setM(int v)  { m = v; update(); }
    void setLightZ(int z) { lightPos.z = z; update(); }
    void setAnimate(bool on) { if (on) animTimer.start(30); else animTimer.stop(); }
    void setUseNormalMap(bool on) { useNormalMap = on; update(); }
    void resetView() { orientation = Mat3(); update(); }

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;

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
    Vec3 lightColor{1, 1, 1}; // domyslnie bialy
    struct SurfaceLook { // wyglad jednej powierzchni
        Vec3 color; // jednolity kolor
        bool useTexture = false; // true -> kolor z tekstury
        QImage texture;
    };
    std::vector<SurfaceLook> looks;  // looks[k] dla patches[k]
    bool useNormalMap = false;
    QImage normalMap; // jedna mapa normalnych dla calego panelu
    std::vector<double> zbuf;

    void renderFill();
    Vec3 shade(const Vec3& P, Vec3 N, const Vec3& IO) const;

    std::vector<Vec3> lightCurve; // V0..V5, a V6 = V0 (krzywa zamknieta, 7 punktow)
    double lightT = 0; // parametr t aktualnej pozycji swiatla
    QTimer animTimer;
    int dragged = -1; // indeks przeciaganego punktu krzywej, -1 = brak
    Vec3 curvePoint(double t) const;
    void updateLightPos();
};
