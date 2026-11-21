#pragma once
#include <QPointF>
#include <functional>
#include <vector>

// Wypelnianie wielokata z sortowaniem krawędzi.
// Dla kazdego piksela wnetrza woła plot(x, y).
void fillPolygonET(const std::vector<QPointF>& pts, int width, int height,
                   const std::function<void(int, int)>& plot);