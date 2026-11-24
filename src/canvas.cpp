#include "canvas.h"
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>
#include <QCoreApplication>

Canvas::Canvas(QWidget* parent) : QWidget(parent) {
    setMinimumSize(600, 600);
    setMouseTracking(false);
    const double pi = 3.14159265358979;
    for (int i = 0; i < 6; ++i) {
        double a = 2 * pi * i / 6;
        lightCurve.push_back({250 * std::cos(a), 250 * std::sin(a), 0});
    }
    connect(&animTimer, &QTimer::timeout, this, [this] {
        lightT += 0.006;
        if (lightT >= 1) lightT -= 1;
        updateLightPos();
        update();
    });
    animTimer.start(30);
    updateLightPos();
    normalMap = QImage(QCoreApplication::applicationDirPath() + "/data/textures/brick_normalmap.png");
}

void Canvas::resizeEvent(QResizeEvent*) {
    frame = QImage(size(), QImage::Format_RGB32);
}

QPointF Canvas::project(const Vec3& p) const {
    return {width() / 2.0 + p.x, height() / 2.0 - p.y};
}

void Canvas::paintEvent(QPaintEvent*) {
    for (auto& mesh : meshes) mesh.rotate(orientation);  // obrót wierzchołków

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

    if (showBezier) { // wielobok Beziera
        painter.setPen(QPen(Qt::red, 1, Qt::DashLine));
        for (const auto& patch : patches)
            for (int i = 0; i < 4; ++i)
                for (int j = 0; j < 4; ++j) {
                    QPointF a = project(orientation * patch.P[i][j]);
                    if (i < 3) painter.drawLine(a, project(orientation * patch.P[i + 1][j]));
                    if (j < 3) painter.drawLine(a, project(orientation * patch.P[i][j + 1]));
                }
    }

    // krzywa swiatła
    const int n = int(lightCurve.size());
    painter.setPen(QPen(Qt::darkGreen, 1, Qt::DashLine)); // wielobok kontrolny
    for (int i = 0; i < n; ++i)
        painter.drawLine(project(lightCurve[i]), project(lightCurve[(i + 1) % n]));
    painter.setPen(QPen(Qt::darkGreen, 2));
    QPointF prev = project(curvePoint(0));
    for (int s = 1; s <= 100; ++s) {
        QPointF cur = project(curvePoint(s / 100.0));
        painter.drawLine(prev, cur);
        prev = cur;
    }
    painter.setBrush(Qt::darkGreen); // punkty kontrolne
    for (const auto& p : lightCurve) {
        QPointF q = project(p);
        painter.drawRect(QRectF(q.x() - 4, q.y() - 4, 8, 8));
    }
    painter.setPen(Qt::black); // aktualne położenie światła
    painter.setBrush(Qt::yellow);
    painter.drawEllipse(project(lightPos), 7, 7);
}

void Canvas::mousePressEvent(QMouseEvent* e) {
    lastMouse = e->pos();
    dragged = -1;
    for (int i = 0; i < int(lightCurve.size()); ++i) {
        QPointF d = project(lightCurve[i]) - e->position();
        if (std::hypot(d.x(), d.y()) < 8) {
            dragged = i;
            break;
        }
    }
}

void Canvas::mouseReleaseEvent(QMouseEvent*) { dragged = -1; }

void Canvas::mouseMoveEvent(QMouseEvent* e) {
    if (!(e->buttons() & Qt::LeftButton)) return;

    if (dragged >= 0) {
        lightCurve[dragged].x = e->position().x() - width() / 2.0;
        lightCurve[dragged].y = height() / 2.0 - e->position().y();
        updateLightPos();
        update();
        return;
    }

    QPoint d = e->pos() - lastMouse;
    lastMouse = e->pos();
    Mat3 dR = Mat3::rotY(d.x() * 0.01) * Mat3::rotX(d.y() * 0.01);
    orientation = dR * orientation;
    update();
}

void Canvas::setPatches(std::vector<BezierSurface> p) {
    patches = std::move(p);
    // domyslny wyglad
    QImage defTex(QCoreApplication::applicationDirPath() + "/data/textures/bricks.png");
    const Vec3 palette[] = {{0.3, 0.55, 1.0}, {1.0, 0.45, 0.75}};
    looks.assign(patches.size(), SurfaceLook{});
    for (size_t k = 0; k < looks.size(); ++k) {
        looks[k].color = palette[k % 2];
        looks[k].texture = defTex;
    }
    rebuildMeshes();
    update();
}

// dokładność siatki
void Canvas::setResolution(int n) {
    resolution = n;
    rebuildMeshes();
    update();
}

// siatka nie zależy od obrotu
void Canvas::rebuildMeshes() {
    meshes.assign(patches.size(), Mesh{});
    for (size_t k = 0; k < patches.size(); ++k)
        meshes[k].build(patches[k], resolution);
}

static int toByte(double c) { return int(std::min(1.0, c) * 255 + 0.5); }

static Vec3 toVec(const QColor& c) { return {c.redF(), c.greenF(), c.blueF()}; }

// kolor tekstury w (u,v)
static Vec3 texel(const QImage& img, double u, double v) {
    int x = std::clamp(int(u * (img.width() - 1) + 0.5), 0, img.width() - 1);
    int y = std::clamp(int(v * (img.height() - 1) + 0.5), 0, img.height() - 1);
    QRgb c = img.pixel(x, y);
    return {qRed(c) / 255.0, qGreen(c) / 255.0, qBlue(c) / 255.0};
}

void Canvas::setLightColor(const QColor& c) { lightColor = toVec(c); update(); }
void Canvas::setSurfaceColor(int k, const QColor& c) { looks[k].color = toVec(c); update(); }
void Canvas::setSurfaceUseTexture(int k, bool on) { looks[k].useTexture = on; update(); }
void Canvas::setSurfaceTexture(int k, const QImage& img) {
    if (!img.isNull()) looks[k].texture = img;
    update();
}

void Canvas::renderFill() {
    const int w = frame.width();
    const int h = frame.height();
    zbuf.assign(size_t(w) * h, 1e300);

    for (size_t k = 0; k < meshes.size(); ++k) {
        const SurfaceLook& look = looks[k]; // wygląd k-tej powierzchni
        for (const auto& t : meshes[k].triangles) {
            const Vertex& A = meshes[k].vertices[t.a];
            const Vertex& B = meshes[k].vertices[t.b];
            const Vertex& C = meshes[k].vertices[t.c];
            QPointF a = project(A.rP), b = project(B.rP), c = project(C.rP);

            // mianownik współrzędnych barycentrycznych
            double det = (b.y() - c.y()) * (a.x() - c.x()) + (c.x() - b.x()) * (a.y() - c.y());
            if (std::abs(det) < 1e-9) continue;

            // rasteryzator zwraca poziome odcinki wnętrza trójkąta
            for (const Span& s : fillPolygon({a, b, c}, w, h)) {
                const int y = s.y;
                for (int x = s.xl; x < s.xr; ++x) {
                    // współrzędne barycentryczne piksela
                    double alpha = ((b.y() - c.y()) * (x - c.x()) + (c.x() - b.x()) * (y - c.y())) / det;
                    double beta = ((c.y() - a.y()) * (x - c.x()) + (a.x() - c.x()) * (y - c.y())) / det;
                    double gamma = 1.0 - alpha - beta;

                    Vec3 P = A.rP * alpha + B.rP * beta + C.rP * gamma;
                    double depth = -P.z;
                    size_t idx = size_t(y) * w + x;
                    if (depth >= zbuf[idx]) continue;
                    zbuf[idx] = depth;

                    // (u,v) piksela
                    double u = A.u * alpha + B.u * beta + C.u * gamma;
                    double v = A.v * alpha + B.v * beta + C.v * gamma;

                    Vec3 N = normalize(A.rN * alpha + B.rN * beta + C.rN * gamma);
                    if (useNormalMap && !normalMap.isNull()) {
                        Vec3 Nt = texel(normalMap, u, v) * 2.0 - Vec3(1, 1, 1);
                        Vec3 Pu = normalize(A.rPu * alpha + B.rPu * beta + C.rPu * gamma);
                        Vec3 Pv = normalize(A.rPv * alpha + B.rPv * beta + C.rPv * gamma);
                        N = normalize(Pu * Nt.x + Pv * Nt.y + N * Nt.z);
                    }

                    Vec3 IO = look.color; // kolor obiektu
                    if (look.useTexture && !look.texture.isNull())
                        IO = texel(look.texture, u, v);

                    Vec3 I = shade(P, N, IO); // oświetlenie Phonga
                    reinterpret_cast<QRgb*>(frame.scanLine(y))[x] =
                        qRgb(toByte(I.x), toByte(I.y), toByte(I.z));
                }
            }
        }
    }
}

Vec3 Canvas::shade(const Vec3& P, Vec3 N, const Vec3& IO) const {
    const Vec3 V(0, 0, 1);
    if (dot(N, V) < 0) N = -N;
    Vec3 L = normalize(lightPos - P);
    double cosNL = std::max(0.0, dot(N, L));
    Vec3 R = normalize(N * (2 * dot(N, L)) - L);
    double cosVR = std::max(0.0, dot(V, R));
    double spec = cosNL > 0 ? ks * std::pow(cosVR, m) : 0.0;
    return mul(lightColor, IO) * (kd * cosNL + spec);
}

// Punkt krzywej Beziera stopnia 6
Vec3 Canvas::curvePoint(double t) const {
    std::vector<Vec3> V = lightCurve;
    V.push_back(lightCurve[0]);
    const int n = int(V.size()) - 1;
    Vec3 r;
    double binom = 1;
    for (int i = 0; i <= n; ++i) {
        r += V[i] * (binom * std::pow(t, i) * std::pow(1 - t, n - i));
        binom = binom * (n - i) / (i + 1);
    }
    return r;
}

void Canvas::updateLightPos() {
    Vec3 c = curvePoint(lightT);
    lightPos.x = c.x;
    lightPos.y = c.y;
}