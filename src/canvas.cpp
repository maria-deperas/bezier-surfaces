#include "canvas.h"
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>
#include <QCoreApplication>

Canvas::Canvas(QWidget* parent) : QWidget(parent) {
    setMinimumSize(600, 600);
    setMouseTracking(false);

    // 6 punktow na okregu; siodmy V6 = V0 dokladamy przy liczeniu
    const double PI = 3.14159265358979;
    for (int i = 0; i < 6; ++i) {
        double a = 2 * PI * i / 6;
        lightCurve.push_back({250 * std::cos(a), 250 * std::sin(a), 0});
    }
    // co 30 ms przesuwamy swiatlo po krzywej i przerysowujemy
    connect(&animTimer, &QTimer::timeout, this, [this] {
        lightT += 0.003;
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

    // krzywa swiatla
    const int n = int(lightCurve.size());
    painter.setPen(QPen(Qt::darkGreen, 1, Qt::DashLine)); // wielobok kontrolny (zamkniety)
    for (int i = 0; i < n; ++i)
        painter.drawLine(project(lightCurve[i]), project(lightCurve[(i + 1) % n]));
    painter.setPen(QPen(Qt::darkGreen, 2)); // sama krzywa: 100 odcinkow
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
    painter.setPen(Qt::black); // aktualne polozenie swiatla
    painter.setBrush(Qt::yellow);
    painter.drawEllipse(project(lightPos), 7, 7);
}

void Canvas::mousePressEvent(QMouseEvent* e) {
    lastMouse = e->pos();
    dragged = -1;
    // kliknieto w punkt krzywej (blizej niz 8 px)? -> bedziemy go przeciagac
    for (int i = 0; i < int(lightCurve.size()); ++i) {
        QPointF d = project(lightCurve[i]) - e->position();
        if (std::hypot(d.x(), d.y()) < 8) { dragged = i; break; }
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
    orientation = dR * orientation;  // R_nowa = R_przyrost * R_aktualna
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

static Vec3 toVec(const QColor& c) { return {c.redF(), c.greenF(), c.blueF()}; }

// kolor tekstury w (u,v): u -> kolumna, v -> wiersz (tekstura przeskalowana do [0,1]x[0,1])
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
    const int w = frame.width(), h = frame.height();
    zbuf.assign(size_t(w) * h, -1e300);

    for (size_t k = 0; k < meshes.size(); ++k) {
        const SurfaceLook& look = looks[k];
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

                // (u,v) piksela - potrzebne do tekstury i mapy normalnych
                double u = A.u * l0 + B.u * l1 + C.u * l2;
                double v = A.v * l0 + B.v * l1 + C.v * l2;

                Vec3 N = normalize(A.rN * l0 + B.rN * l1 + C.rN * l2);
                if (useNormalMap && !normalMap.isNull()) {
                    // kolor [0,1] -> wektor [-1,1]
                    Vec3 Nt = texel(normalMap, u, v) * 2.0 - Vec3(1, 1, 1);
                    Vec3 Pu = normalize(A.rPu * l0 + B.rPu * l1 + C.rPu * l2);
                    Vec3 Pv = normalize(A.rPv * l0 + B.rPv * l1 + C.rPv * l2);
                    // N = M * Nt, M = [Pu, Pv, N] (kolumny)
                    N = normalize(Pu * Nt.x + Pv * Nt.y + N * Nt.z);
                }

                Vec3 IO = look.color;
                if (look.useTexture && !look.texture.isNull())
                    IO = texel(look.texture, u, v);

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

// Punkt krzywej Beziera stopnia 6 (V0..V5 + V6=V0) algorytmem de Casteljau
Vec3 Canvas::curvePoint(double t) const {
    std::vector<Vec3> q = lightCurve;
    q.push_back(lightCurve[0]); // V6 = V0
    for (int r = 1; r < int(q.size()); ++r) // kolejne poziomy
        for (int i = 0; i + r < int(q.size()); ++i)
            q[i] = q[i] * (1 - t) + q[i + 1] * t; // interpolacja liniowa sasiadow
    return q[0];
}

// x,y z krzywej, z zostaje z suwaka (plaszczyzna z = const)
void Canvas::updateLightPos() {
    Vec3 c = curvePoint(lightT);
    lightPos.x = c.x;
    lightPos.y = c.y;
}