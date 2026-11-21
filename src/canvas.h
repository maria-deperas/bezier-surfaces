#pragma once
#include <QImage>
#include <QPoint>
#include <QWidget>
#include <vector>
#include "bezierpatch.h"

class Canvas : public QWidget {
    Q_OBJECT
public:
    explicit Canvas(QWidget* parent = nullptr);
    void setPatches(std::vector<BezierPatch> p) { patches = std::move(p); update(); }

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;

private:
    std::vector<BezierPatch> patches;
    Mat3 orientation;
    QImage frame;
    QPoint lastMouse;
    QPointF project(const Vec3& p) const;
};
