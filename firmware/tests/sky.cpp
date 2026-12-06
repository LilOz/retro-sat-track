#include "sky.hpp"
#include <cmath>

int main() {
    constexpr int64_t utc = 1796342400;
    const auto sun = orbit::sunDirection(utc);
    if (std::abs(std::hypot(sun.x, sun.y, sun.z) - 1) > 1e-5 || sun.x > -0.9 || sun.z > -.3) return 1;
    return 0;
}
