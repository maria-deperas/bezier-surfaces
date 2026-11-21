#pragma once
#include "mathutil.h"

// Powierzchnia Beziera, zadana siatka 4x4 punktów kontrolnych
class BezierSurface {
public:
    Vec3 P[4][4];

    Vec3 point(double u, double v) const; // P(u,v) - punkt na powierzchni
    Vec3 du(double u, double v) const; // Pu(u,v) - wektor styczny w kierunku u
    Vec3 dv(double u, double v) const; // Pv(u,v) - wektor styczny w kierunku v
    Vec3 normal(double u, double v) const; // normalize(Pu x Pv)
};

double bernstein(int n, int i, double t);
