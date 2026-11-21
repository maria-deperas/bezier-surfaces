#pragma once
#include "mathutil.h"

// Bikubiczny plat Beziera. P[i][j]: i <-> u, j <-> v (wiersz pliku nr 4*i + j).
class BezierPatch {
public:
    Vec3 P[4][4];

    Vec3 point(double u, double v) const;   // P(u,v)
    Vec3 du(double u, double v) const;      // Pu(u,v)
    Vec3 dv(double u, double v) const;      // Pv(u,v)
    Vec3 normal(double u, double v) const;  // normalize(Pu x Pv)
};

double bernstein(int n, int i, double t);
