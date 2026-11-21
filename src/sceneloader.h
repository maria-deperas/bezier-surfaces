#pragma once
#include "bezierpatch.h"
#include <string>
#include <vector>

// Czyta plik: kolejne grupy po 16 wierszy "x y z". Rzuca std::runtime_error przy bledzie.
std::vector<BezierSurface> loadPatches(const std::string& path);
