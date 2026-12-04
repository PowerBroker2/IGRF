#include <IGRFModel.h>
#include <wmm.h>

void setup()
{
    Serial.begin(115200);
}

void loop()
{
    const int command = Serial.read();
    if (command != 'i' && command != 'w')
        return;

    const geomagnetic::Evaluator evaluate =
        command == 'i' ? geomagnetic::evaluateIgrf : geomagnetic::evaluateWmm;
    const geomagnetic::Query query{37.7749, -122.4194, 0.0, 2025.0};
    geomagnetic::Field field;
    if (!evaluate(query, field)) {
        Serial.println("Model unavailable for query");
        return;
    }
    Serial.print(command == 'i' ? "IGRF" : "WMM");
    Serial.print(" NED (nT): ");
    Serial.print(field.mag_field_nt[0], 3);
    Serial.print(", ");
    Serial.print(field.mag_field_nt[1], 3);
    Serial.print(", ");
    Serial.println(field.mag_field_nt[2], 3);
}
