#pragma once
#include "beziersurface.h"
#include <string>
#include <vector>

std::vector<BezierSurface> loadPatches(const std::string& path);