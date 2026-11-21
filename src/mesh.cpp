#include "mesh.h"

void Mesh::build(const BezierSurface& s, int n) {
    vertices.clear();
    triangles.clear();
    // wierzcholek (i,j): u = i/n, v = j/n, indeks i*(n+1)+j
    for (int i = 0; i <= n; ++i)
        for (int j = 0; j <= n; ++j) {
            Vertex vx;
            vx.u = double(i) / n;
            vx.v = double(j) / n;
            vx.P  = s.point(vx.u, vx.v);
            vx.Pu = s.du(vx.u, vx.v);
            vx.Pv = s.dv(vx.u, vx.v);
            vx.N  = normalize(cross(vx.Pu, vx.Pv));
            vertices.push_back(vx);
        }
    // kazda kratke a-b / c-d dzielimy przekatna b-c na 2 trojkaty
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            int a = i * (n + 1) + j, b = a + 1;
            int c = a + (n + 1),     d = c + 1;
            triangles.push_back({a, b, c});
            triangles.push_back({b, d, c});
        }
}

void Mesh::rotate(const Mat3& R) {
    for (auto& vx : vertices) {
        vx.rP  = R * vx.P; // punkt: obrot wokol (0,0,0)
        vx.rPu = R * vx.Pu; // wektory: ten sam wzor
        vx.rPv = R * vx.Pv;
        vx.rN  = normalize(R * vx.N); // po obrocie normalizujemy
    }
}