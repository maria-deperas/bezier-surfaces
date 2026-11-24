#include "beziersurface.h"

// wielomian Bernsteina
double bernstein(int n, int i, double t) {
    static const int binom[4][4] = {{1, 0, 0, 0}, {1, 1, 0, 0}, {1, 2, 1, 0}, {1, 3, 3, 1}}; // trójkąt Pascala
    return binom[n][i] * std::pow(t, i) * std::pow(1.0 - t, n - i); // C(n,i) * t^i * (1-t)^(n-i)
}

// punkt leżący na powierzchni
// P(u,v) = suma po i,j z P[i][j] * B_i^3(u) * B_j^3(v), u,v z [0,1]
Vec3 BezierSurface::point(double u, double v) const {
    Vec3 r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            r += P[i][j] * (bernstein(3, i, u) * bernstein(3, j, v));
    return r;
}

// pochodna cząstkowa powierzchni po u
// Pu = 3 * suma (P[i+1][j]-P[i][j]) * B_i^2(u) * B_j^3(v)
Vec3 BezierSurface::du(double u, double v) const {
    Vec3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            r += (P[i + 1][j] - P[i][j]) * (bernstein(2, i, u) * bernstein(3, j, v));
    return r * 3.0;
}

// pochodna cząstkowa powierzchni po v
Vec3 BezierSurface::dv(double u, double v) const {
    Vec3 r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 3; ++j)
            r += (P[i][j + 1] - P[i][j]) * (bernstein(3, i, u) * bernstein(2, j, v));
    return r * 3.0;
}

// normalna - wektor prostopadły do płaszczyzny stycznej
Vec3 BezierSurface::normal(double u, double v) const {
    return normalize(cross(du(u, v), dv(u, v)));
}
