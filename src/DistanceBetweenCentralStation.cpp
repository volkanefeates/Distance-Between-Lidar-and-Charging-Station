#include <iostream>
#include <vector>
#include <cmath>
std::vector<std::vector<int>> calculateAnglesPoint();

std::vector<double> calculateDistances()
{
    std::vector<std::vector<int>> points = calculateAnglesPoint();
    double x = 0.0, y = 0.0;
    std::vector<double> distances;
    
    for (auto &p : points)
    {
        double distance = std::sqrt(std::pow(x - p[0], 2) + std::pow(y - p[1], 2));
        distances.push_back(distance);
    }

    return distances;
}
