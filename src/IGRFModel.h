#ifndef IGRF_MODEL_H_
#define IGRF_MODEL_H_

/** @file IGRFModel.h
 *  @brief Checked, date- and altitude-aware IGRF evaluation.
 */
#include "GeomagneticField.h"

namespace geomagnetic {

/** @brief Evaluate the embedded IGRF model at a WGS84 position.
 *
 * @param query Geodetic angles in degrees, ellipsoidal height of at least
 *        -10,000 m, and decimal year within the embedded model's inclusive validity range.
 * @param field Receives local NED components and angles. Failure leaves it unchanged.
 * @return True on success. The supplied longitude defines horizontal axes at a geographic pole.
 */
bool evaluateIgrf(const Query& query, Field& field);

} // namespace geomagnetic
#endif
