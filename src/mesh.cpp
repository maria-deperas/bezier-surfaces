#include "mesh.h"

void Mesh::build(const BezierSurface& s, int n) {
    vertices.clear();
    triangles.clear();
    // wierzchołek (i,j): u = i/n, v = j/n, indeks i*(n+1)+j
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
    // każdą kratkę a-b / c-d dzielimy na 2 trójkąty przekątną b-c
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            int a = i * (n + 1) + j;
            int b = a + 1;
            int c = a + (n + 1);
            int d = c + 1;
            triangles.push_back({a, b, c});
            triangles.push_back({b, d, c});
        }
}

void Mesh::rotate(const Mat3& R) {
    for (auto& vx : vertices) {
        vx.rP  = R * vx.P; // obracamy punkt wokół (0, 0, 0)
        // wektory styczne obracamy tą samą macierzą
        vx.rPu = R * vx.Pu;
        vx.rPv = R * vx.Pv;
        vx.rN  = normalize(R * vx.N); // po obrocie normalizujemy
    }
}