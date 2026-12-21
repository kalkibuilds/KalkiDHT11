#include <KalkiDHT11.h>

// Data pin for NodeMCU ESP8266.
KalkiDHT11 sensor(4);  // NodeMCU label D2 (GPIO4)

void setup() {
  Serial.begin(115200);
  const KalkiDHT11::Status status = sensor.begin();
  if (status != KalkiDHT11::OK) {
    Serial.println(KalkiDHT11::statusText(status));
    while (true) delay(1000);
  }
  // Let sensor power and the pull-up settle before polling.
  delay(2100);
}

void loop() {
  KalkiDHT11::Reading sample;
  const KalkiDHT11::Status status = sensor.read(sample);
  // Print measurements only after a complete frame passes the checksum.
  if (status == KalkiDHT11::OK) {
    Serial.print(F("Temperature (C): "));
    Serial.print(sample.temperatureC, 1);
    Serial.print(F("  Humidity (%RH): "));
    Serial.println(sample.humidityRH, 1);
  } else {
    // The error says what failed; a rejected frame is not a measurement.
    Serial.println(KalkiDHT11::statusText(status));
  }
  // Keep the normal sampling interval even when a read fails.
  delay(5100);
}
