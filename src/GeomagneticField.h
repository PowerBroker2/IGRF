#ifndef GEOMAGNETIC_FIELD_API_H_
#define GEOMAGNETIC_FIELD_API_H_

/** @file GeomagneticField.h
 *  @brief Shared value types for WMM and IGRF. Both libraries ship this header.
 */
namespace geomagnetic {

/** @brief A geodetic magnetic field query using WGS84. */
struct Query {
  double latitude_deg;  ///< North-positive geodetic latitude in [-90, 90] degrees.
  double longitude_deg; ///< East-positive longitude in degrees. Full turns wrap.
  double altitude_m;    ///< Height above the WGS84 ellipsoid in meters.
  double decimal_year;  ///< Calendar year plus the elapsed fraction of that year.
};

/** @brief Magnetic field resolved in local geodetic north, east and down. */
struct Field {
  float mag_field_nt[3];  ///< North, east and down field components in nanoteslas.
  float horz_intensity_nt; ///< Horizontal intensity in nanoteslas.
  float declination_deg;   ///< Declination in degrees east of true north.
  float inclination_deg;   ///< Inclination in degrees down from horizontal.
  float total_intensity_nt; ///< Total intensity in nanoteslas.
};

/** @brief Checked evaluator accepting a query and preserving the field on failure. */
using Evaluator = bool (*)(const Query&, Field&);

} // namespace geomagnetic
#endif
