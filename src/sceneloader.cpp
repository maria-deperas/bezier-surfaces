#include "sceneloader.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

std::vector<BezierSurface> loadPatches(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Nie można otworzyć pliku: " + path);

    std::vector<Vec3> pts;
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        Vec3 p;
        if (ss >> p.x >> p.y >> p.z) pts.push_back(p);  // puste wiersze pomijamy
    }
    if (pts.empty() || pts.size() % 16 != 0)
        throw std::runtime_error("Liczba punktow musi byc wielokrotnoscia 16, jest: " + std::to_string(pts.size()));

    std::vector<BezierSurface> patches(pts.size() / 16);
    for (size_t k = 0; k < pts.size(); ++k)
        patches[k / 16].P[(k % 16) / 4][k % 4] = pts[k];
    return patches;
}