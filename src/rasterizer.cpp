#include "rasterizer.h"
#include <algorithm>
#include <cmath>

namespace {
struct Edge {
    int yMax; // pierwsza linia, na ktorej krawedz juz NIE jest aktywna
    double x; // x przeciecia z biezaca linia
    double dxdy; // przyrost x na 1 linie (1/m)
};
}

void fillPolygonET(const std::vector<QPointF>& pts, int width, int height,
                   const std::function<void(int, int)>& plot) {
    const int n = int(pts.size());
    if (n < 3) return;

    double minY = pts[0].y(), maxY = pts[0].y();
    for (const auto& p : pts) { minY = std::min(minY, p.y()); maxY = std::max(maxY, p.y()); }
    const int yStart = std::max(0, int(std::ceil(minY)));
    const int yEnd   = std::min(height, int(std::ceil(maxY)));
    if (yStart >= yEnd) return;

    // kubelek na kazda linie y; krawedz idzie do kubelka swojego gornego konca
    std::vector<std::vector<Edge>> ET(yEnd - yStart);
    for (int i = 0; i < n; ++i) {
        QPointF p = pts[i], q = pts[(i + 1) % n];
        if (p.y() > q.y()) std::swap(p, q); // p = gorny koniec
        int y0 = int(std::ceil(p.y())), y1 = int(std::ceil(q.y()));
        if (y0 == y1) continue; // pozioma: pomijamy
        double dxdy = (q.x() - p.x()) / (q.y() - p.y());
        double x = p.x() + (y0 - p.y()) * dxdy; // x na linii y0
        if (y0 < yStart) { x += (yStart - y0) * dxdy; y0 = yStart; }
        if (y0 >= yEnd) continue;
        ET[y0 - yStart].push_back({y1, x, dxdy});
    }

    // Linia po linii z AET
    std::vector<Edge> AET;
    for (int y = yStart; y < yEnd; ++y) {
        for (const Edge& e : ET[y - yStart]) AET.push_back(e); // dodaj nowe
        AET.erase(std::remove_if(AET.begin(), AET.end(),
                                 [y](const Edge& e) { return e.yMax <= y; }), AET.end()); // usun zakonczone
        std::sort(AET.begin(), AET.end(),
                  [](const Edge& a, const Edge& b) { return a.x < b.x; }); // sortuj po x
        for (size_t i = 0; i + 1 < AET.size(); i += 2) { // pary 1-2, 3-4...
            int xl = std::max(0, int(std::ceil(AET[i].x)));
            int xr = std::min(width, int(std::ceil(AET[i + 1].x)));
            for (int x = xl; x < xr; ++x) plot(x, y);
        }
        for (Edge& e : AET) e.x += e.dxdy; // nastepna linia
    }
}