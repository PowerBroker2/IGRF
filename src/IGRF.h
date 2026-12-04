#pragma once
#include <math.h>
#include "IGRFModel.h"
#include "IGRF_LUTs.h"

#define IGRF_LAT_MIN (IGRF_LATS[0]) ///< Southern limit of the legacy grid in degrees.
#define IGRF_LAT_MAX (IGRF_LATS[IGRF_NUM_LATS - 1]) ///< Northern limit of the legacy grid in degrees.
#define IGRF_LON_MIN (IGRF_LONS[0]) ///< Western endpoint of the legacy grid in degrees.
#define IGRF_LON_MAX (IGRF_LONS[IGRF_NUM_LONS - 1]) ///< Eastern endpoint of the legacy grid in degrees.

/** @cond INTERNAL */
namespace igrf_legacy_detail {
template<bool flash>
static inline float read(const float& value)
{
#if defined(__AVR__)
    if (flash)
        return pgm_read_float(&value);
#endif
    return value;
}

template<bool flash>
static inline float interpolate(float lat_deg, float lon_deg,
                                const float table[IGRF_NUM_LATS][IGRF_NUM_LONS])
{
    if (!isfinite(lat_deg) || !isfinite(lon_deg))
        return NAN;

    if (lat_deg < IGRF_LATS[0]) {
        lat_deg = IGRF_LATS[0];
    } else if (lat_deg > IGRF_LATS[IGRF_NUM_LATS - 1]) {
        lat_deg = IGRF_LATS[IGRF_NUM_LATS - 1];
    }

    const float lon_span = IGRF_LONS[IGRF_NUM_LONS - 1] - IGRF_LONS[0];

    if (lon_deg < IGRF_LON_MIN || lon_deg >= IGRF_LON_MAX) {
        lon_deg = fmodf(lon_deg - IGRF_LON_MIN, lon_span);
        if (lon_deg < 0.0f)
            lon_deg += lon_span;
        lon_deg += IGRF_LON_MIN;
    }

    // ---- Grid coordinates ----
    const float inv_res = 1.0f / IGRF_RESOLUTION_DEG;

    float lat_idx = (lat_deg - IGRF_LATS[0]) * inv_res;
    float lon_idx = (lon_deg - IGRF_LONS[0]) * inv_res;

    int lat0 = (int)lat_idx;
    int lon0 = (int)lon_idx;

    // ---- Safety clamp ----
    if (lat0 >= IGRF_NUM_LATS - 1) lat0 = IGRF_NUM_LATS - 2;
    if (lon0 >= IGRF_NUM_LONS - 1) lon0 = IGRF_NUM_LONS - 2;

    float lat_f = lat_idx - lat0;
    float lon_f = lon_idx - lon0;

    const float one_minus_lat = 1.0f - lat_f;
    const float one_minus_lon = 1.0f - lon_f;

    const float v00 = read<flash>(table[lat0][lon0]);
    const float v10 = read<flash>(table[lat0 + 1][lon0]);
    const float v01 = read<flash>(table[lat0][lon0 + 1]);
    const float v11 = read<flash>(table[lat0 + 1][lon0 + 1]);

    return
        v00 * one_minus_lat * one_minus_lon +
        v10 * lat_f          * one_minus_lon +
        v01 * one_minus_lat * lon_f +
        v11 * lat_f          * lon_f;
}
} // namespace igrf_legacy_detail
/** @endcond */

/** @brief Interpolate a scalar on the existing fixed-date grid.
 *
 * @param lat_deg Latitude in degrees, clamped to the grid latitude limits.
 * @param lon_deg East-positive longitude in degrees, wrapped by whole turns.
 * @param table A built-in table or a custom RAM table on the same grid.
 * @return Interpolated scalar, or NaN for non-finite coordinates.
 */
static inline float igrf_bilinear_interp(float lat_deg, float lon_deg,
                                         const float table[IGRF_NUM_LATS][IGRF_NUM_LONS])
{
#if defined(__AVR__)
    if (table == IGRF_BN || table == IGRF_BE || table == IGRF_BD || table == IGRF_BMAG ||
        table == IGRF_DECLINATION_DEG || table == IGRF_INCLINATION_DEG)
        return igrf_legacy_detail::interpolate<true>(lat_deg, lon_deg, table);
#endif
    return igrf_legacy_detail::interpolate<false>(lat_deg, lon_deg, table);
}

/** @brief Look up the fixed-date north component in nT.
 *
 * @param lat Latitude in degrees.
 * @param lon East-positive longitude in degrees.
 * @return The interpolated north component, or NaN for invalid input.
 */
static inline float igrf_Bn(float lat, float lon)
{
    return igrf_legacy_detail::interpolate<true>(lat, lon, IGRF_BN);
}

/** @brief Look up the fixed-date east component in nT.
 *
 * @param lat Latitude in degrees.
 * @param lon East-positive longitude in degrees.
 * @return The interpolated east component, or NaN for invalid input.
 */
static inline float igrf_Be(float lat, float lon)
{
    return igrf_legacy_detail::interpolate<true>(lat, lon, IGRF_BE);
}

/** @brief Look up the fixed-date down component in nT.
 *
 * @param lat Latitude in degrees.
 * @param lon East-positive longitude in degrees.
 * @return The interpolated down component, or NaN for invalid input.
 */
static inline float igrf_Bd(float lat, float lon)
{
    return igrf_legacy_detail::interpolate<true>(lat, lon, IGRF_BD);
}

/** @brief Return the magnitude of the interpolated fixed-date vector.
 *
 * @param lat Latitude in degrees.
 * @param lon East-positive longitude in degrees.
 * @return Total intensity in nT, or NaN for invalid input.
 */
static inline float igrf_Bmag(float lat, float lon)
{
    const float n = igrf_Bn(lat, lon), e = igrf_Be(lat, lon), d = igrf_Bd(lat, lon);
    return sqrtf(n*n + e*e + d*d);
}

/** @brief Return the declination of the interpolated fixed-date vector.
 *
 * @param lat Latitude in degrees.
 * @param lon East-positive longitude in degrees.
 * @return Degrees east of true north, or NaN for invalid input.
 */
static inline float igrf_declination(float lat, float lon)
{
    return atan2f(igrf_Be(lat, lon), igrf_Bn(lat, lon)) * 57.29577951308232f;
}

/** @brief Return the inclination of the interpolated fixed-date vector.
 *
 * @param lat Latitude in degrees.
 * @param lon East-positive longitude in degrees.
 * @return Degrees down from horizontal, or NaN for invalid input.
 */
static inline float igrf_inclination(float lat, float lon)
{
    const float n = igrf_Bn(lat, lon), e = igrf_Be(lat, lon);
    return atan2f(igrf_Bd(lat, lon), sqrtf(n*n + e*e)) * 57.29577951308232f;
}
