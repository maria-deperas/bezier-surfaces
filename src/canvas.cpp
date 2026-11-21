#include "canvas.h"
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>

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
    for (auto& mesh : meshes) mesh.rotate(orientation);  // obrot wierzcholkow

    frame.fill(Qt::white);
    if (showFill) renderFill();

    QPainter painter(this);
    painter.drawImage(0, 0, frame);

    if (showMesh) { // krawedzie trojkatow po obrocie
        painter.setPen(QPen(Qt::black, 1));
        for (const auto& mesh : meshes)
            for (const auto& t : mesh.triangles) {
                QPointF a = project(mesh.vertices[t.a].rP);
                QPointF b = project(mesh.vertices[t.b].rP);
                QPointF c = project(mesh.vertices[t.c].rP);
                painter.drawLine(a, b);
                painter.drawLine(b, c);
                painter.drawLine(c, a);
            }
    }

    if (showBezier) { // wielobok Beziera (siatka kontrolna 4x4)
        painter.setPen(QPen(Qt::red, 1, Qt::DashLine));
        for (const auto& patch : patches)
            for (int i = 0; i < 4; ++i)
                for (int j = 0; j < 4; ++j) {
                    QPointF a = project(orientation * patch.P[i][j]);
                    if (i < 3) painter.drawLine(a, project(orientation * patch.P[i + 1][j]));
                    if (j < 3) painter.drawLine(a, project(orientation * patch.P[i][j + 1]));
                }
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

void Canvas::setPatches(std::vector<BezierSurface> p) {
    patches = std::move(p);
    rebuildMeshes();
    update();
}

void Canvas::setResolution(int n) {
    resolution = n;
    rebuildMeshes();
    update();
}

// siatka zalezy tylko od powierzchni i suwaka, nie od obrotu
void Canvas::rebuildMeshes() {
    meshes.assign(patches.size(), Mesh{});
    for (size_t k = 0; k < patches.size(); ++k)
        meshes[k].build(patches[k], resolution);
}

static int toByte(double c) { return int(std::min(1.0, c) * 255 + 0.5); }

void Canvas::renderFill() {
    const int w = frame.width(), h = frame.height();
    zbuf.assign(size_t(w) * h, -1e300);   // "-nieskonczonosc": nic jeszcze nie narysowane

    for (size_t k = 0; k < meshes.size(); ++k) {
        const Vec3 IO = objectColors[k % objectColors.size()];
        for (const auto& t : meshes[k].triangles) {
            const Vertex& A = meshes[k].vertices[t.a];
            const Vertex& B = meshes[k].vertices[t.b];
            const Vertex& C = meshes[k].vertices[t.c];
            QPointF a = project(A.rP), b = project(B.rP), c = project(C.rP);

            // mianownik wsp. barycentrycznych (= 2 * pole trojkata ze znakiem)
            double det = (b.y() - c.y()) * (a.x() - c.x()) + (c.x() - b.x()) * (a.y() - c.y());
            if (std::abs(det) < 1e-9) continue;   // trojkat widziany "z boku"

            fillPolygonET({a, b, c}, w, h, [&](int x, int y) {
                // wspolrzedne barycentryczne piksela
                double l0 = ((b.y() - c.y()) * (x - c.x()) + (c.x() - b.x()) * (y - c.y())) / det;
                double l1 = ((c.y() - a.y()) * (x - c.x()) + (a.x() - c.x()) * (y - c.y())) / det;
                double l2 = 1.0 - l0 - l1;

                Vec3 P = A.rP * l0 + B.rP * l1 + C.rP * l2;   // punkt 3D (z interpolowane)
                size_t idx = size_t(y) * w + x;
                if (P.z <= zbuf[idx]) return;                // cos blizszego juz tu jest
                zbuf[idx] = P.z;

                Vec3 N = normalize(A.rN * l0 + B.rN * l1 + C.rN * l2);
                Vec3 I = shade(P, N, IO);
                reinterpret_cast<QRgb*>(frame.scanLine(y))[x] =
                    qRgb(toByte(I.x), toByte(I.y), toByte(I.z));
            });
        }
    }
}

// I = kd*IL*IO*cos(N,L) + ks*IL*IO*cos^m(V,R)
Vec3 Canvas::shade(const Vec3& P, Vec3 N, const Vec3& IO) const {
    const Vec3 V(0, 0, 1);
    if (dot(N, V) < 0) N = -N;               // widzimy druga strone -> odwracamy N
    Vec3 L = normalize(lightPos - P);
    double cosNL = std::max(0.0, dot(N, L));
    Vec3 R = normalize(N * (2 * dot(N, L)) - L);
    double cosVR = std::max(0.0, dot(V, R));
    double spec = cosNL > 0 ? ks * std::pow(cosVR, m) : 0.0; // swiatlo za powierzchnia: bez odblasku
    return mul(lightColor, IO) * (kd * cosNL + spec);
}
