// Decides when the pump may run and for how long. It uses no Arduino code, so it can be tested on
// a computer.
//
// The rules: water only for a good reading that says "dry" twice in a row; never more than one dose
// at a time, never two within the soak time, never more than the day's limit. What was given is
// written down before the water flows, so a restart in the middle cannot give it again. If two
// doses do not make the soil wetter, something is wrong (no water, the hose fell off, the probe
// moved), and watering stops until the soil gets wet in another way or somebody switches it on.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace water {

constexpr uint32_t kDayS = 86400;
constexpr float kRisePercent = 3.0f;     // a dose has to make the soil at least this much wetter
constexpr float kUnlockPercent = 5.0f;   // more than the slow drift of a probe
constexpr float kEnoughPercent = 5.0f;   // go on until this far above the limit
constexpr uint8_t kMostUselessDoses = 2;
constexpr uint8_t kDryReadings = 2;

struct Limits {
  uint32_t doseS, dayS, soakS;
};

// Kept in the flash. ageS counts only the time that the unit was running, so after a restart or a
// flat battery a dose looks younger than it is. That can only delay the next one.
struct Dose {
  uint32_t ageS;
  uint32_t plannedMs;  // what the limits count
  uint32_t ranMs;      // what the report tells
};
constexpr size_t kDoses = 16;
struct Ledger {
  Dose doses[kDoses];  // newest first; plannedMs 0 is an empty place
  float before;        // moisture just before the newest dose
  uint32_t judging;    // 1 until its effect was looked at
  uint32_t useless;    // doses in a row that did not make the soil wetter
};

enum Verdict : uint8_t { kWater, kWetEnough, kSwitchedOff, kNotSure, kSoaking, kDayUsed, kStopped, kWeakBattery };

class Planner {
 public:
  Ledger ledger;
  explicit Planner(const Limits& limits) : limits_(limits) { memset(&ledger, 0, sizeof(ledger)); }

  bool stopped() const { return ledger.useless >= kMostUselessDoses; }

  void pass(uint32_t seconds) {
    for (Dose& d : ledger.doses) {
      if (!d.plannedMs) continue;
      d.ageS = d.ageS > UINT32_MAX - seconds ? UINT32_MAX : d.ageS + seconds;
    }
  }

  uint32_t plannedMs24h() const { return sum(&Dose::plannedMs); }
  uint32_t ranMs24h() const { return sum(&Dose::ranMs); }

  // A usable reading: did the last dose help? Returns true if the ledger changed.
  bool look(float percent) {
    if (stopped()) {
      if (percent < ledger.before + kUnlockPercent) return false;
      ledger.useless = 0;  // wetter after all: watered by hand, by rain, or late
      ledger.judging = 0;
      return true;
    }
    if (!ledger.judging || ledger.doses[0].ageS < limits_.soakS) return false;
    ledger.judging = 0;
    ledger.useless = percent >= ledger.before + kRisePercent ? 0 : ledger.useless + 1;
    return true;
  }

  // An unusable reading breaks the row of dry ones.
  void unsure() { dryReadings_ = 0; }

  Verdict decide(float percent, int32_t below, bool switchedOn, bool batteryGood, uint32_t wantedS) {
    const float until = below + (filling_ ? kEnoughPercent : 0.0f);
    if (below <= 0 || percent >= until) {
      dryReadings_ = 0;
      filling_ = false;
      return kWetEnough;
    }
    if (dryReadings_ < kDryReadings) dryReadings_++;
    if (!switchedOn) return kSwitchedOff;
    if (stopped()) return kStopped;
    if (soaking()) return kSoaking;
    if (doseMs(wantedS) == 0) return kDayUsed;
    if (!batteryGood) return kWeakBattery;
    if (dryReadings_ < kDryReadings) return kNotSure;
    return kWater;
  }

  bool soaking() const { return ledger.doses[0].plannedMs && ledger.doses[0].ageS < limits_.soakS; }

  // How long the pump may run now, 0 if the day's limit leaves less than a whole dose.
  uint32_t doseMs(uint32_t wantedS) const {
    const uint32_t s = wantedS < limits_.doseS ? wantedS : limits_.doseS;
    if (ledger.doses[kDoses - 1].plannedMs && ledger.doses[kDoses - 1].ageS < kDayS) return 0;
    return plannedMs24h() + s * 1000 <= limits_.dayS * 1000 ? s * 1000 : 0;
  }

  // Writes a dose down. Save the ledger after this, and run the pump only if that worked.
  void begin(uint32_t ms, float percent) {
    memmove(&ledger.doses[1], &ledger.doses[0], sizeof(Dose) * (kDoses - 1));
    ledger.doses[0].ageS = 0;
    ledger.doses[0].plannedMs = ledger.doses[0].ranMs = ms;
    ledger.before = percent;
    ledger.judging = 1;
    dryReadings_ = 0;
    filling_ = true;
  }

  // The pump has stopped. A run that a weak battery cut short says nothing about the hose.
  void end(uint32_t ranMs) {
    ledger.doses[0].ranMs = ranMs;
    if (ranMs < ledger.doses[0].plannedMs / 2) ledger.judging = 0;
  }

  // Somebody switched watering on: try again.
  void forgive() {
    ledger.useless = 0;
    ledger.judging = 0;
  }

 private:
  uint32_t sum(uint32_t Dose::*what) const {
    uint32_t ms = 0;
    for (const Dose& d : ledger.doses) {
      if (d.plannedMs && d.ageS < kDayS) ms += d.*what;
    }
    return ms;
  }

  Limits limits_;
  uint8_t dryReadings_ = 0;
  bool filling_ = false;
};

}  // namespace water
