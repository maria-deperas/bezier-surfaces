#pragma once
#include "beziersurface.h"
#include <vector>

// Wierzchołek siatki
struct Vertex {
    double u = 0, v = 0; // parametry wierzcholka
    Vec3 P, Pu, Pv, N; // przed obrotem
    Vec3 rP, rPu, rPv, rN; // po obrocie
};

// trójkąt - 3 indeksy macierzy do tablicy vertices
struct Triangle { int a, b, c; };

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    void build(const BezierSurface& s, int n); // buduje siatkę powierzchni s z n podziałami
    void rotate(const Mat3& R); // oblicza pola r* dla macierzy obrotu R
};