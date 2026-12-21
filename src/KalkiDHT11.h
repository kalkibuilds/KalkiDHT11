#ifndef KALKI_DHT11_H
#define KALKI_DHT11_H
#include <Arduino.h>

class KalkiDHT11 {
public:
  enum Status {
    OK, NOT_BEGUN, INVALID_PIN, WARMING_UP, TOO_SOON, BUS_LOW,
    NO_RESPONSE, FRAME_TIMEOUT, BAD_TIMING, BAD_CHECKSUM, INVALID_DATA
  };

  struct Reading {
    float temperatureC;
    float humidityRH;
  };

  explicit KalkiDHT11(uint32_t pin);
  Status begin();
  // On failure, leaves out unchanged. Does not return a cached sample.
  Status read(Reading &out);
  static const char *statusText(Status status);

private:
  uint32_t pin_;
  bool begun_;
  bool attempted_;
  uint32_t started_;
  uint32_t lastAttempt_;
  bool waitFor(uint8_t level, uint32_t timeoutUs, uint32_t &edge) const;
};
#endif
