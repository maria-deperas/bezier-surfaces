#include "canvas.h"
#include <QMouseEvent>
#include <QPainter>

Canvas::Canvas(QWidget* parent) : QWidget(parent) {
    setMinimumSize(600, 600);
    setMouseTracking(false);
}

void Canvas::resizeEvent(QResizeEvent*) {
    frame = QImage(size(), QImage::Format_RGB32);
}

QPointF Canvas::project(const Vec3& p) const {
    return {width() / 2.0 + p.x, height() / 2.0 - p.y};
}

void Canvas::paintEvent(QPaintEvent*) {
    frame.fill(Qt::white);

    QPainter painter(this);
    painter.drawImage(0, 0, frame);

    painter.setPen(QPen(Qt::darkGray, 1, Qt::DashLine));
    for (const auto& patch : patches)
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) {
                QPointF a = project(orientation * patch.P[i][j]);
                if (i < 3) painter.drawLine(a, project(orientation * patch.P[i + 1][j]));
                if (j < 3) painter.drawLine(a, project(orientation * patch.P[i][j + 1]));
            }
}

void Canvas::mousePressEvent(QMouseEvent* e) { lastMouse = e->pos(); }

void Canvas::mouseMoveEvent(QMouseEvent* e) {
    if (!(e->buttons() & Qt::LeftButton)) return;
    QPoint d = e->pos() - lastMouse;
    lastMouse = e->pos();
    Mat3 dR = Mat3::rotY(d.x() * 0.01) * Mat3::rotX(d.y() * 0.01);
    orientation = dR * orientation;  // R_nowa = R_przyrost * R_aktualna
    update();
}
