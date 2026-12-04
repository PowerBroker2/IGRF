#include <IGRFModel.h>

void setup()
{
    Serial.begin(115200);
}

void loop()
{
    if (Serial.read() != 't')
        return;

    const geomagnetic::Query query{37.7749, -122.4194, 0.0, 2025.0};
    geomagnetic::Field field;
    if (!geomagnetic::evaluateIgrf(query, field)) {
        Serial.println("Invalid IGRF query");
        return;
    }
    Serial.print("North (nT): ");
    Serial.println(field.mag_field_nt[0], 3);
    Serial.print("East (nT): ");
    Serial.println(field.mag_field_nt[1], 3);
    Serial.print("Down (nT): ");
    Serial.println(field.mag_field_nt[2], 3);
    Serial.print("Declination (deg): ");
    Serial.println(field.declination_deg, 5);
    Serial.print("Inclination (deg): ");
    Serial.println(field.inclination_deg, 5);
}
