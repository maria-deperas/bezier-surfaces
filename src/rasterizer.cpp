#include "rasterizer.h"
#include <algorithm>
#include <cmath>

namespace {
struct Edge {
    int yMax; // pierwsza linia, na której krawędź już nie jest aktywna
    double x; // bieżące x przecięcia z aktualną linią
    double dxdy; // o ile zmienia się x na jedną linię
    bool operator<(const Edge& o) const { return x < o.x; } // krawędzie porównujemy po x
};
}

// Wypełnianie wielokąta algorytmem z sortowaniem krawędzi
std::vector<Span> fillPolygon(const std::vector<QPointF>& pts, int width, int height) {
    const int n = int(pts.size());
    std::vector<Span> spans;
    if (n < 3) return spans; // mniej niż 3 punkty to nie wielokąt

    // zakres linii, które wielokąt może zamalować (y rośnie w dół ekranu)
    double minY = pts[0].y(), maxY = pts[0].y();
    for (const auto& p : pts) {
        minY = std::min(minY, p.y());
        maxY = std::max(maxY, p.y());
    }
    // ceil - pierwsza całkowita linia nie wyżej niż wielokąt
    const int yStart = std::max(0, int(std::ceil(minY)));
    const int yEnd = std::min(height, int(std::ceil(maxY)));
    if (yStart >= yEnd) return spans;

    // jeden kubełek na każdą linię, krawędź idzie do kubełka swojego górnego końca
    std::vector<std::vector<Edge>> edgeBucket(yEnd - yStart);
    for (int i = 0; i < n; ++i) {
        QPointF p = pts[i], q = pts[(i + 1) % n];
        if (p.y() > q.y()) std::swap(p, q); // p - górny koniec
        int y0 = int(std::ceil(p.y())); // pierwsza linia, na której krawędź jest aktywna
        int y1 = int(std::ceil(q.y())); // pierwsza linia, na której już nie jest
        if (y0 == y1) continue; // pozioma / nie przecina żadnej linii - pomijamy
        double dxdy = (q.x() - p.x()) / (q.y() - p.y());
        double x = p.x() + (y0 - p.y()) * dxdy; // x na linii y0
        if (y0 < yStart) {
            x += (yStart - y0) * dxdy;
            y0 = yStart;
        }
        if (y0 >= yEnd) continue;
        edgeBucket[y0 - yStart].push_back({y1, x, dxdy});
    }

    std::vector<Edge> activeEdges;
    for (int y = yStart; y < yEnd; ++y) {
        // dodaj krawędzie, które zaczynają się na tej linii
        for (const Edge& e : edgeBucket[y - yStart]) activeEdges.push_back(e);
        // usuń krawędzie, które już się skończyły
        for (size_t i = 0; i < activeEdges.size(); ) {
            if (activeEdges[i].yMax <= y) activeEdges.erase(activeEdges.begin() + i);
            else ++i;
        }
        // posortuj po x
        std::sort(activeEdges.begin(), activeEdges.end());
        // wypełnij co drugi odcinek między kolejnymi krawędziami
        for (size_t i = 0; i + 1 < activeEdges.size(); i += 2) {
            int xl = std::max(0, int(std::ceil(activeEdges[i].x)));
            int xr = std::min(width, int(std::ceil(activeEdges[i + 1].x)));
            if (xl < xr) spans.push_back({y, xl, xr});
        }
        for (Edge& e : activeEdges) e.x += e.dxdy; // nastepna linia
    }
    return spans;
}