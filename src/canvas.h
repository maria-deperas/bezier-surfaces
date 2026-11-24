#pragma once
#include <QImage>
#include <QPoint>
#include <QWidget>
#include <vector>
#include <QTimer>
#include <QColor>
#include "beziersurface.h"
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
    void setShowMesh(bool on) { showMesh = on; update(); }
    void setShowFill(bool on) { showFill = on; update(); }
    void setKd(int v) { kd = v / 100.0; update(); }
    void setKs(int v) { ks = v / 100.0; update(); }
    void setM(int v) { m = v; update(); }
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
    // geometria
    std::vector<BezierSurface> patches;
    std::vector<Mesh> meshes;
    int resolution = 10;
    void rebuildMeshes();

    // widok
    Mat3 orientation;
    QPoint lastMouse;
    QPointF project(const Vec3& p) const;
    QImage frame;

    // co rysować
    bool showBezier = true, showMesh = true, showFill = true;
    bool useNormalMap = false;

    // wyglad powierzchni
    struct SurfaceLook {
        Vec3 color; // jednolity kolor
        bool useTexture = false; // true -> kolor z tekstury
        QImage texture;
    };
    std::vector<SurfaceLook> looks;
    QImage normalMap;

    // oświetlenie
    double kd = 0.5, ks = 0.5;
    int m = 20;
    Vec3 lightPos{0, 0, 300};
    Vec3 lightColor{1, 1, 1}; // domyslnie bialy
    Vec3 shade(const Vec3& P, Vec3 N, const Vec3& IO) const;

    // rysowanie wypełnienia
    std::vector<double> zbuf;
    void renderFill();

    // animowane światło
    std::vector<Vec3> lightCurve; // krzywa zamknięta - 7 punktów
    double lightT = 0; // parametr t  - aktualna pozycja światła
    QTimer animTimer;
    int dragged = -1;
    Vec3 curvePoint(double t) const;
    void updateLightPos();
};
