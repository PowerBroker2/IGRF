# International Geomagnetic Reference Field

Predict Earth's main magnetic field at a position and date using the bundled IGRF coefficients. The Arduino and C++11 library evaluates them with fixed-size storage and no heap allocation. The [generated metadata](src/IGRFModelMetadata.inc) gives the exact supported dates in this checkout. [IAGA IGRF releases](https://www.iaga-aiga.org/igrf/).

## Evaluate IGRF-14

```cpp
#include <IGRFModel.h>

const geomagnetic::Query query{37.7749, -122.4194, 0.0, 2025.0};
geomagnetic::Field field;
if (geomagnetic::evaluateIgrf(query, field)) {
    const float declinationDeg = field.declination_deg;
    const float downNt = field.mag_field_nt[2];
}
```

| Query member | Meaning |
| --- | --- |
| `latitude_deg` | Geodetic latitude in degrees, north positive, from −90 to +90 |
| `longitude_deg` | Geodetic longitude in degrees, east positive. Whole turns wrap |
| `altitude_m` | Meters above the WGS84 ellipsoid. Convert mean sea level height before calling |
| `decimal_year` | Calendar year plus the elapsed fraction of that calendar year |

`Field::mag_field_nt` stores local north, east, and down in nanoteslas. `horz_intensity_nt` and `total_intensity_nt` are magnitudes in nanoteslas. Declination is in degrees east of true north and inclination is in degrees below the horizontal. At a geographic pole, longitude selects the meridian that defines the horizontal axes. A failed query returns `false` and preserves the output. The library checks dates, finite coordinates, and a numerical altitude floor of −10,000 m.

The evaluator interpolates between the published five-year Gauss coefficient epochs, then applies the published secular variation through the end of the prediction interval. For IGRF-14 that means interpolation from 1900.0 through 2025.0 and a prediction through 2030.0. The geodetic position is converted to geocentric radius and colatitude for synthesis, then the vector is rotated back into local geodetic NED. The pole calculation uses the continuous limits of the spherical harmonics. [IGRF-14 technical paper](https://doi.org/10.1186/s40623-025-02360-0).

IGRF models the large-scale internal field. Local disturbances, magnetic storms, and magnetometer calibration can affect measured values. For a robotics estimator, evaluate when date or position changes materially, reuse the field in the high-rate loop, and rotate the NED vector into the estimator's frame. [IAGA model limitations](https://www.ncei.noaa.gov/products/international-geomagnetic-reference-field/health-warning).

## Switch between IGRF and WMM

Install both libraries when the application needs both backends. Include their model headers and select an evaluator.

```cpp
#include <IGRFModel.h>
#include <wmm.h>

geomagnetic::Evaluator evaluate =
    useIgrf ? geomagnetic::evaluateIgrf : geomagnetic::evaluateWmm;

const geomagnetic::Query query{37.7749, -122.4194, 0.0, 2026.0};
geomagnetic::Field field;
if (evaluate(query, field)) {
    // The units, field order and return contract are identical for either model.
}
```

Each library ships the same [GeomagneticField.h](src/GeomagneticField.h) contract and builds independently. IGRF accepts the final prediction date, while WMM selects an embedded edition whose end date is exclusive. The models use different coefficients and can legitimately give different field predictions for the same query. Decide which model to use when processing a data set so the model choice stays consistent.

## Fixed-date grid

`IGRF.h` also exposes the original two-argument `igrf_Bn`, `igrf_Be`, `igrf_Bd`, `igrf_Bmag`, `igrf_declination`, and `igrf_inclination` helpers. They interpolate on a 10° grid at zero ellipsoidal height for January 1, 2026, clamping latitude to ±80°. Magnitude and angles come from the interpolated vector, including across angular wrap. Non-finite coordinates produce NaN. On AVR, use these helpers or `igrf_bilinear_interp` to read the built-in grid from flash. Include `IGRFModel.h` to use only the full evaluator.

The optional [grid generator](extras/make_IGRF_tables.py) uses NumPy, pandas and ppigrf. The fixed-date grid has its own regeneration workflow.

## Build and test

For Arduino, place the library under the sketchbook's `libraries` directory. Open the [standalone example](examples/IGRF_example/IGRF_example.ino), set the monitor to 115200 baud and send `t`. The [interchange example](examples/Geomagnetic_switch/Geomagnetic_switch.ino) accepts `i` for IGRF and `w` for WMM.

```sh
cmake -S . -B build
cmake --build build
cd build
ctest --output-on-failure
```

To include the optional WMM integration test, add `-DIGRF_WMM_SOURCE=../wmm` to the configure command for adjacent checkouts. The tests cover independently computed IGRF-14 field components, date interpolation, the secular variation interval, pole continuity, and legacy grid lookups. Public headers contain Doxygen and VS Code hover documentation.

## Import a new IGRF release

1. Replace the [active coefficient input](extras/models/igrfcoeffs.txt) with the new IAGA coefficient text file. The bundled input preserves the IGRF-14 coefficient values in normalized text form. [IAGA downloads](https://www.iaga-aiga.org/igrf/)
2. From the repository root, generate and check the [coefficient table](src/IGRFGeneratedCoefficients.inc) and [date metadata](src/IGRFModelMetadata.inc) with Python 3.8 or later.

   ```sh
   python extras/make_IGRF_coefficients.py
   python extras/make_IGRF_coefficients.py --check
   ```

3. Review the generated source SHA-256 and date range. Refresh the [reference cases](tests/IgrfReferenceCases.inc) using an independent implementation with the new official coefficients, then run the CMake tests.

The [importer](extras/make_IGRF_coefficients.py) reads the declared harmonic degree, main-field epochs, and final prediction interval from the source. It rejects unsupported degrees, missing or duplicate coefficients, irregular epoch spacing, and malformed prediction labels. Generated hashes describe the local input with LF line endings.
