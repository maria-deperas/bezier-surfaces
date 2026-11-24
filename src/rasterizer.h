#pragma once
#include <QPointF>
#include <vector>

// Wypelnianie wielokata z sortowaniem krawędzi.
struct Span { int y, xl, xr; };
std::vector<Span> fillPolygon(const std::vector<QPointF>& pts, int width, int height);