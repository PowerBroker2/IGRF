#include <wmm.h>
#include <IGRFModel.h>

#include <cmath>

int main() {
    const geomagnetic::Query query{-80, 240, 100000, 2025.0};
    geomagnetic::Field wmm{}, igrf{};
    const geomagnetic::Evaluator first = geomagnetic::evaluateWmm;
    const geomagnetic::Evaluator second = geomagnetic::evaluateIgrf;
    if (!first(query, wmm) || !second(query, igrf))
        return 1;
    if (std::abs(wmm.mag_field_nt[0] - 5907.6) > .06 ||
        !std::isfinite(igrf.total_intensity_nt) || igrf.total_intensity_nt <= 0)
        return 2;
    const geomagnetic::Query historical{-80, 240, 100000, 1900.0};
    if (first(historical, wmm) || !second(historical, igrf) ||
        std::abs(wmm.mag_field_nt[0] - 5907.6) > .06)
        return 3;
}
