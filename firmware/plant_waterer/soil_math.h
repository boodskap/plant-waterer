// Arithmetic of the soil probe, from the soil sensor. It uses no Arduino code, so it can also be tested on a computer.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace soil {

constexpr uint16_t kNoReading = 0xFFFF;

// A working probe gives about 1 to 3 V. The pin is held at 0 V until the probe is switched on,
// so close to 0 V means that the probe is missing, has no power or has a broken wire.
constexpr uint16_t kLowestMv = 300;
constexpr uint16_t kHighestMv = 3250;  // a short to the supply

// The two calibration voltages must be at least this far apart to say anything.
constexpr int32_t kLeastSpanMv = 100;

// This far above the dry calibration, the probe is most likely in the air and not in the soil.
constexpr int32_t kAirMarginMv = 150;

// Middle value of a short list, which it sorts in place. Ignores stray readings.
inline uint16_t median(uint16_t* values, size_t count) {
  if (count == 0) return kNoReading;
  for (size_t i = 1; i < count; i++) {
    const uint16_t v = values[i];
    size_t j = i;
    for (; j > 0 && values[j - 1] > v; j--) values[j] = values[j - 1];
    values[j] = v;
  }
  return values[count / 2];
}

// Two raw readings with the same reference, the probe and the 3.3 V supply, to the voltage the
// probe would give at exactly 3.3 V. Its output follows its supply, which sags with a low battery.
inline uint16_t probeMv(uint32_t rawProbe, uint32_t rawSupply) {
  if (rawSupply == 0) return kNoReading;
  const uint32_t mv = (rawProbe * 3300 + rawSupply / 2) / rawSupply;
  return mv < kLowestMv || mv > kHighestMv ? kNoReading : static_cast<uint16_t>(mv);
}

// The same two readings, taken while the probe is off and the chip's own resistor (11 to 16 kOhm)
// holds the pin at 0 V. If the XIAO's D0 pin was not cut, the radio board's 10 kOhm to 3.3 V lifts
// it to about 1.7 to 2 V, and every reading would look drier than the soil is.
inline bool pulledUp(uint32_t rawProbe, uint32_t rawSupply) {
  return rawProbe * 3300 >= rawSupply * kLowestMv;
}

inline bool calibrated(int32_t dryMv, int32_t wetMv) { return dryMv - wetMv >= kLeastSpanMv; }

// A reading that watering may rely on. False without a reading, with calibration voltages that
// make no sense, and when the probe reads far drier than dry soil: then it has come out of the
// pot, or its ground wire is broken.
inline bool usable(uint16_t mv, int32_t dryMv, int32_t wetMv) {
  return mv != kNoReading && calibrated(dryMv, wetMv) && mv <= dryMv + kAirMarginMv;
}

// Moisture between the dry (0) and the wet (100) calibration. It can lie outside 0 to 100, so that
// a rise in very dry soil still shows. The wetter the soil, the lower the voltage.
inline float moisture(uint16_t mv, int32_t dryMv, int32_t wetMv) {
  return 100.0f * (dryMv - static_cast<int32_t>(mv)) / (dryMv - wetMv);
}

inline float shown(float percent) { return percent < 0 ? 0.0f : (percent > 100 ? 100.0f : percent); }

}  // namespace soil
