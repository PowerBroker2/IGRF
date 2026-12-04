#include "IGRF.h"

#include <cmath>
#include <cstdio>
#include <limits>

using namespace geomagnetic;

namespace {
#include "IGRFModelMetadata.inc"
int failures;

void check(bool passed, const char* label) {
    if (!passed) {
        std::fprintf(stderr, "FAIL: %s\n", label);
        ++failures;
    }
}

bool near(double a, double b, double tolerance = .01) {
    return std::abs(a - b) <= tolerance;
}

struct Expected {
    Query query;
    double ned[3];
};

constexpr Expected references[] = {
#include "IgrfReferenceCases.inc"
};

void referenceField() {
    for (const auto& item : references) {
        Field field{};
        check(evaluateIgrf(item.query, field), "reference query");
        for (int i = 0; i < 3; ++i)
            check(near(field.mag_field_nt[i], item.ned[i]), "reference NED component");
        const double horizontal = std::hypot(item.ned[0], item.ned[1]);
        constexpr double degrees = 57.29577951308232;
        check(near(field.horz_intensity_nt, horizontal)
           && near(field.total_intensity_nt, std::hypot(horizontal, item.ned[2]))
           && near(field.declination_deg, degrees * std::atan2(item.ned[1], item.ned[0]), .00001)
           && near(field.inclination_deg, degrees * std::atan2(item.ned[2], horizontal), .00001),
           "derived field elements");
    }
}

void edgeCases() {
    Field start{}, middle{}, end{}, retained{};
    for (int i = 0; i < 2; ++i) {
        const double base = i == 0 ? 1995 : lastModelYear;
        check(evaluateIgrf({37, -124, 1600, base}, start) &&
              evaluateIgrf({37, -124, 1600, base + 2.5}, middle) &&
              evaluateIgrf({37, 236, 1600, base + 5}, end), "epoch endpoints and longitude wrapping");
        for (int j = 0; j < 3; ++j)
            check(near(2 * middle.mag_field_nt[j], start.mag_field_nt[j] + end.mag_field_nt[j]), "linear field interpolation");
    }
    for (double sign = -1; sign <= 1; sign += 2) {
        check(evaluateIgrf({sign * 90, 17, 0, 2025}, start) &&
              evaluateIgrf({sign * 89.9999999, 17, 0, 2025}, middle) &&
              evaluateIgrf({sign * 90, 107, 0, 2025}, end), "exact poles and approach meridian");
        for (int j = 0; j < 3; ++j)
            check(near(start.mag_field_nt[j], middle.mag_field_nt[j]), "polar continuity");
        check(near(end.mag_field_nt[0], -sign * start.mag_field_nt[1]) &&
              near(end.mag_field_nt[1], sign * start.mag_field_nt[0]) &&
              near(end.mag_field_nt[2], start.mag_field_nt[2]), "polar axes rotate with the meridian");
    }
    retained.total_intensity_nt = 123.0f;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    check(!evaluateIgrf({0, 0, 0, firstModelYear - .1}, retained) &&
          !evaluateIgrf({0, 0, 0, predictionEndYear + .1}, retained) &&
          !evaluateIgrf({91, 0, 0, 2025}, retained) &&
          !evaluateIgrf({0, 0, -10001, 2025}, retained) &&
          !evaluateIgrf({0, nan, 0, 2025}, retained) &&
          !evaluateIgrf({0, 0, 1e40, 2025}, retained) &&
          retained.total_intensity_nt == 123.0f, "invalid input preserves output");
}

void grid() {
    const float n = igrf_Bn(20, 10), e = igrf_Be(20, 10), d = igrf_Bd(20, 10);
    check(igrf_Bn(20, 730) == n && igrf_Be(20, -710) == e &&
          igrf_Bd(20, 730) == d && igrf_Be(20, -180) == igrf_Be(20, 180), "legacy longitude wrapping");
    check(near(igrf_Bmag(20, 10), std::sqrt(n*n + e*e + d*d)) &&
          near(igrf_declination(20, 10), std::atan2(e, n) * 57.29577951308232) &&
          std::isnan(igrf_Bd(std::numeric_limits<float>::quiet_NaN(), 0)), "legacy vector invariants and checks");
    check(near(n, 34686.256034) && near(e, 1086.305300) && near(d, 13662.630269),
          "fixed 2026 grid node");
}
} // namespace

int main() {
    referenceField();
    edgeCases();
    grid();
    return failures != 0;
}
