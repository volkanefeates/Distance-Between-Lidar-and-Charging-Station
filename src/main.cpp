#include <iostream> 
#include <vector>   
#include <cmath>

std::vector<double> calculateDistances();  
int main()
{
    std::vector<double> distances = calculateDistances();

    for (const auto &d : distances)
    {
        std::cout << "Distance: " << d << std::endl;
    }

    return 0;
}
