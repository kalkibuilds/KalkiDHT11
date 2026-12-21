#include "KalkiDHT11.h"
#if defined(ARDUINO_ARCH_ESP32)
#include <driver/gpio.h>
#endif

namespace {
// Wait for stable power at startup and space even failed requests.
const uint32_t kWarmupMs = 1100;
const uint32_t kIntervalMs = 2100;
const uint32_t kPulseTimeoutUs = 125;
bool between(uint32_t n, uint32_t lower, uint32_t upper) {
  return n >= lower && n <= upper;
}
bool supportedPin(uint32_t pin) {
#if defined(ARDUINO_ARCH_ESP32)
  // ESP-IDF's GPIO predicate may shift by pin; bound it first.
  if (pin >= GPIO_NUM_MAX || !GPIO_IS_VALID_OUTPUT_GPIO(pin)) return false;
#if defined(CONFIG_IDF_TARGET_ESP32)
  if (pin >= 6 && pin <= 11) return false; // Classic ESP32 flash pins.
#endif
  return true;
#elif defined(ARDUINO_ARCH_ESP8266)
  return pin <= 16 && (pin < 6 || pin > 11);
#elif defined(ARDUINO_ARCH_STM32)
  return digitalPinToPinName(pin) != NC;
#elif defined(NUM_DIGITAL_PINS)
  return pin < NUM_DIGITAL_PINS;
#else
  return true;
#endif
}
}

KalkiDHT11::KalkiDHT11(uint32_t pin)
    : pin_(pin), begun_(false), attempted_(false), started_(0), lastAttempt_(0) {}

KalkiDHT11::Status KalkiDHT11::begin() {
  if (!supportedPin(pin_)) return INVALID_PIN;
  // Leave the bus released; an external pull-up sets a stable idle high.
  pinMode(pin_, INPUT);
  started_ = static_cast<uint32_t>(millis());
  begun_ = true;
  attempted_ = false;
  return OK;
}

bool KalkiDHT11::waitFor(uint8_t level, uint32_t limit, uint32_t &edge) const {
  const uint32_t start = static_cast<uint32_t>(micros());
  for (;;) {
    const int state = digitalRead(pin_);
    const uint32_t now = static_cast<uint32_t>(micros());
    // Unsigned subtraction also works when the microsecond timer wraps.
    if (now - start > limit) return false;
    if (state == level) {
      edge = now;
      return true;
    }
  }
}

KalkiDHT11::Status KalkiDHT11::read(Reading &out) {
  if (!begun_) return NOT_BEGUN;
  const uint32_t now = static_cast<uint32_t>(millis());
  if (now - started_ < kWarmupMs && !attempted_) return WARMING_UP;
  if (attempted_ && now - lastAttempt_ < kIntervalMs) return TOO_SOON;
  lastAttempt_ = now;
  attempted_ = true;
  if (digitalRead(pin_) == LOW) return BUS_LOW;

  // Imitate an open-drain host: drive low, then release without driving high.
  digitalWrite(pin_, LOW);
  pinMode(pin_, OUTPUT);
  delay(20);
  pinMode(pin_, INPUT);

  // Expect the released line to rise, then the sensor's ~80 us low/high response.
  uint32_t releaseHigh, responseStart, responseRise, dataStart;
  if (!waitFor(HIGH, kPulseTimeoutUs, releaseHigh)) return BUS_LOW;
  if (!waitFor(LOW, kPulseTimeoutUs, responseStart)) return NO_RESPONSE;
  if (!waitFor(HIGH, kPulseTimeoutUs, responseRise) ||
      !waitFor(LOW, kPulseTimeoutUs, dataStart)) return FRAME_TIMEOUT;
  if (!between(responseRise - responseStart, 55, 115) ||
      !between(dataStart - responseRise, 55, 115)) return BAD_TIMING;

  // Read 40 bits, most significant bit first. Each starts with a ~50 us low.
  uint8_t bytes[5] = {0, 0, 0, 0, 0};
  for (uint8_t i = 0; i < 40; ++i) {
    uint32_t bitRise, nextLow;
    if (!waitFor(HIGH, kPulseTimeoutUs, bitRise) ||
        !waitFor(LOW, kPulseTimeoutUs, nextLow)) return FRAME_TIMEOUT;
    const uint32_t lowUs = bitRise - dataStart;
    const uint32_t highUs = nextLow - bitRise;
    if (!between(lowUs, 30, 75)) return BAD_TIMING;
    // Leave a reject band between the nominal 26-28 us and 70 us pulses.
    uint8_t dataBit;
    if (between(highUs, 15, 40)) dataBit = 0;
    else if (between(highUs, 50, 105)) dataBit = 1;
    else return BAD_TIMING;
    bytes[i >> 3] = static_cast<uint8_t>((bytes[i >> 3] << 1) | dataBit);
    dataStart = nextLow;
  }

  // The final byte must equal the low eight bits of the four data bytes' sum.
  if (static_cast<uint8_t>(bytes[0] + bytes[1] + bytes[2] + bytes[3]) != bytes[4])
    return BAD_CHECKSUM;

  // Reject malformed tenths before writing a new result to the caller.
  const uint8_t fraction = bytes[3] & 0x7f;
  if (bytes[0] > 100 || bytes[1] > 9 || fraction > 9 ||
      (bytes[0] == 100 && bytes[1] != 0) || bytes[2] > 80)
    return INVALID_DATA;

  const float magnitude = bytes[2] + 0.1f * fraction;
  out.temperatureC = (bytes[3] & 0x80) ? -magnitude : magnitude;
  out.humidityRH = bytes[0] + 0.1f * bytes[1];
  return OK;
}

const char *KalkiDHT11::statusText(Status status) {
  switch (status) {
    case OK: return "OK";
    case NOT_BEGUN: return "Call begin() first";
    case INVALID_PIN: return "Invalid data pin";
    case WARMING_UP: return "Sensor warming up";
    case TOO_SOON: return "Wait at least 2.1 seconds between attempts";
    case BUS_LOW: return "Bus held low; check wiring and pull-up";
    case NO_RESPONSE: return "No sensor response";
    case FRAME_TIMEOUT: return "Sensor frame timed out";
    case BAD_TIMING: return "Unexpected pulse timing";
    case BAD_CHECKSUM: return "Checksum mismatch";
    case INVALID_DATA: return "Malformed sensor data";
    default: return "Unknown status";
  }
}
