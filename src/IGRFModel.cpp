#include "IGRFModel.h"

#include <float.h>
#include <math.h>
#if defined(__AVR__) || defined(__IMXRT1062__)
#include <avr/pgmspace.h>
#define IGRF_FLASH PROGMEM
#else
#define IGRF_FLASH
#endif

namespace geomagnetic {
namespace {
constexpr double pi = 3.14159265358979323846;
#include "IGRFModelMetadata.inc"
#include "IGRFGeneratedCoefficients.inc"
constexpr int lastEpoch = (lastModelYear - firstModelYear) / epochStep;
static_assert(sizeof(coefficientTable) / sizeof(coefficientTable[0]) == lastEpoch + 2,
              "Each IGRF epoch needs its own row plus one secular-variation row.");
static_assert(sizeof(coefficientTable[0]) / sizeof(coefficientTable[0][0]) ==
                  maxDegree * (maxDegree + 2), "Incomplete IGRF harmonic table.");

float readCoefficient(const float& value) {
#if defined(__AVR__)
  return pgm_read_float(&value);
#else
  return value;
#endif
}

struct Epoch {
  const float* base;
  const float* next;
  double baseWeight;
  double nextWeight;

  double coefficient(int index) const {
    return baseWeight * readCoefficient(base[index]) + nextWeight * readCoefficient(next[index]);
  }
};

struct Legendre {
  double value;
  double derivative;
  double overSin;
};

struct Components {
  double north;
  double east;
  double down;
};

// Evaluate P(n,m), its colatitude derivative and P(n,m)/sin(colatitude).
// The quotient recurrence stays finite at both poles for every m > 0.
Components synthesize(const Epoch& epoch, double sinTheta, double cosTheta,
                      double sinLon, double cosLon, double radiusRatio) {
  static constexpr double reciprocal[] = {0, 1, 1.0/2, 1.0/3, 1.0/4, 1.0/5, 1.0/6,
       1.0/7, 1.0/8, 1.0/9, 1.0/10, 1.0/11, 1.0/12, 1.0/13};
  static_assert(maxDegree < sizeof(reciprocal) / sizeof(reciprocal[0]), "Unsupported IGRF degree.");
  double power[maxDegree + 1];
  power[0] = radiusRatio * radiusRatio;
  for (int n = 1; n <= maxDegree; ++n)
    power[n] = power[n-1] * radiusRatio;

  double cosOrder = 1.0, sinOrder = 0.0;
  Legendre diagonal{1.0, 0.0, 0.0};
  Components field{0.0, 0.0, 0.0};
  int index = 0;
  for (int m = 0; m <= maxDegree; ++m) {
    if (m > 0) {
      const double newCos = cosOrder*cosLon - sinOrder*sinLon;
      sinOrder = sinOrder*cosLon + cosOrder*sinLon;
      cosOrder = newCos;
      const int factor = 2*m - 1;
      diagonal = {factor*sinTheta*diagonal.value,
                  factor*(cosTheta*diagonal.value + sinTheta*diagonal.derivative),
                  factor*diagonal.value};
    }
    Legendre current = diagonal;
    Legendre previous{0.0, 0.0, 0.0};
    for (int n = m; n <= maxDegree; ++n) {
      if (n > m) {
        const double a = (2*n - 1) * cosTheta;
        const double b = n + m - 1;
        const double scale = reciprocal[n-m];
        const Legendre next{
            scale*(a*current.value - b*previous.value),
            scale*(a*current.derivative - (2*n - 1)*sinTheta*current.value - b*previous.derivative),
            scale*(a*current.overSin - b*previous.overSin)};
        previous = current;
        current = next;
      }
      if (n == 0)
        continue;
      const double g = epoch.coefficient(index++);
      const double h = m == 0 ? 0.0 : epoch.coefficient(index++);
      const double term = power[n] * (g*cosOrder + h*sinOrder);
      field.north += term * current.derivative;
      field.east += m * power[n] * (g*sinOrder - h*cosOrder) * current.overSin;
      field.down -= (n + 1) * term * current.value;
    }
  }
  return field;
}
} // namespace

bool evaluateIgrf(const Query& query, Field& field) {
  if (!isfinite(query.decimal_year) || query.decimal_year < firstModelYear || query.decimal_year > predictionEndYear ||
      !isfinite(query.latitude_deg) || fabs(query.latitude_deg) > 90.0 ||
      !isfinite(query.longitude_deg) || !isfinite(query.altitude_m) || query.altitude_m < -10000.0)
    return false;

  const double progress = (query.decimal_year - firstModelYear) / epochStep;
  const bool prediction = query.decimal_year >= lastModelYear;
  const int index = prediction ? lastEpoch : static_cast<int>(progress);
  const double fraction = progress - index;
  const Epoch epoch{coefficientTable[index], coefficientTable[index+1],
                    prediction ? 1.0 : 1.0 - fraction,
                    prediction ? query.decimal_year - lastModelYear : fraction};

  double longitude = query.longitude_deg;
  if (longitude < -180.0 || longitude >= 180.0) {
    longitude = fmod(longitude, 360.0);
    if (longitude >= 180.0)
      longitude -= 360.0;
    else if (longitude < -180.0)
      longitude += 360.0;
  }
  const double phi = query.latitude_deg * (pi / 180.0);
  const double lambda = longitude * (pi / 180.0);
  const bool pole = fabs(query.latitude_deg) == 90.0;
  const double sinLat = pole ? copysign(1.0, query.latitude_deg) : sin(phi);
  const double cosLat = pole ? 0.0 : cos(phi);
  constexpr double semiMajorM = 6378137.0;
  constexpr double flattening = 1.0 / 298.257223563;
  constexpr double eccentricitySquared = flattening * (2.0 - flattening);
  constexpr double referenceRadius = 6371200.0;
  const double primeVertical = semiMajorM / sqrt(1.0 - eccentricitySquared*sinLat*sinLat);
  const double rho = (primeVertical + query.altitude_m)*cosLat / referenceRadius;
  const double z = ((1.0 - eccentricitySquared)*primeVertical + query.altitude_m)*sinLat / referenceRadius;
  const double radius = sqrt(rho*rho + z*z);
  if (!isfinite(radius) || radius <= 0.0)
    return false;

  const double sinTheta = rho / radius;
  const double cosTheta = z / radius;
  const Components spherical = synthesize(epoch, sinTheta, cosTheta, sin(lambda), cos(lambda), 1.0 / radius);
  const double cosTilt = sinLat*cosTheta + cosLat*sinTheta;
  const double sinTilt = sinLat*sinTheta - cosLat*cosTheta;
  const double north = spherical.north*cosTilt + spherical.down*sinTilt;
  const double east = spherical.east;
  const double down = spherical.down*cosTilt - spherical.north*sinTilt;
  const double horizontal = sqrt(north*north + east*east);
  const double total = sqrt(horizontal*horizontal + down*down);
  if (!(total <= FLT_MAX))
    return false;
  const float totalNt = static_cast<float>(total);
  if (!(totalNt > 0.0f))
    return false;

  field = {{static_cast<float>(north), static_cast<float>(east), static_cast<float>(down)},
           static_cast<float>(horizontal), static_cast<float>(atan2(east, north)*(180.0 / pi)),
           static_cast<float>(atan2(down, horizontal)*(180.0 / pi)), totalNt};
  return true;
}
} // namespace geomagnetic
#undef IGRF_FLASH
