#pragma once
#include "bezierpatch.h"
#include <vector>

// Wierzcholek siatki
struct Vertex {
    double u = 0, v = 0; // parametry wierzcholka
    Vec3 P, Pu, Pv, N; // przed obrotem
    Vec3 rP, rPu, rPv, rN; // po obrocie
};

// Trojkat = 3 indeksy do Mesh::vertices (wspolny wierzcholek obracamy raz)
struct Triangle { int a, b, c; };

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    void build(const BezierSurface& s, int n); // n podzialow w u i v
    void rotate(const Mat3& R);
};