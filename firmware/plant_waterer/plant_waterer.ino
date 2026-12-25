// Solar plant waterer: Seeed XIAO nRF52840 + Wio-SX1262 + capacitive soil probe + a small pump in a
// container. Measures the soil and gives a limited amount of water when it is dry. Sleeping, radio,
// LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
#include "sensor_node.h"
#include "soil_math.h"
#include "water_plan.h"

// The only analog pin that the radio does not use. The radio board still has a resistor to 3.3 V and
// a button on it, so the XIAO's D0 pin must be cut before the boards are joined. See the README.
constexpr uint8_t PIN_PROBE = D0;
constexpr uint8_t PIN_PROBE_POWER = D6;  // PNP transistor: LOW switches the probe on
// The pump runs only while this pin keeps changing: a capacitor blocks a steady level, high or low.
// So the pump stops within about a fifth of a second when the program hangs, crashes or restarts.
constexpr uint8_t PIN_PUMP = D7;

constexpr const char* LEDGER_FILE = "/water";
constexpr uint32_t SAVE_AGE_EVERY_S = 6 * 3600;  // seldom, to spare the flash
constexpr uint32_t WATCHDOG_S = 26 * 3600;       // longer than two of the longest periods

struct SavedLedger {
  water::Ledger ledger;
  uint32_t check;
};

water::Planner planner(water::Limits{MOST_DOSE_S, MOST_DAY_S, SOAK_S});

uint32_t checkOf(const water::Ledger& l) {
  const uint8_t key[16] = {};
  return static_cast<uint32_t>(sensorlink::siphash24(key, reinterpret_cast<const uint8_t*>(&l), sizeof(l)));
}

bool loadLedger(water::Ledger& to) {
  static SavedLedger saved;
  if (!readFile(LEDGER_FILE, &saved, sizeof(saved)) || saved.check != checkOf(saved.ledger)) return false;
  to = saved.ledger;
  return true;
}

// True only if the flash really holds it now.
bool saveLedger() {
  static SavedLedger saved;
  static water::Ledger back;
  saved.ledger = planner.ledger;
  saved.check = checkOf(saved.ledger);
  return writeFile(LEDGER_FILE, &saved, sizeof(saved)) && loadLedger(back) && memcmp(&back, &planner.ledger, sizeof(back)) == 0;
}

uint16_t measureProbe() {
  uint16_t readings[15];
  // 0 to 3.6 V, because a dry probe and the supply can both be above 3.0 V
  analogReference(AR_INTERNAL);
  const uint32_t rawOff = analogRead(PIN_PROBE);
  if (soil::pulledUp(rawOff, analogReadVDD())) {  // D0 was not cut: no reading beats a wrong one
    analogReference(AR_INTERNAL_3_0);
    return soil::kNoReading;
  }
  // The pin has been held at 0 V, so the probe's output starts from there and settles quickly.
  pinMode(PIN_PROBE, INPUT);
  digitalWrite(PIN_PROBE_POWER, LOW);
  delay(500);
  for (uint16_t& r : readings) {
    const uint32_t raw = analogRead(PIN_PROBE);
    r = soil::probeMv(raw, analogReadVDD());
    delay(10);
  }
  analogReference(AR_INTERNAL_3_0);  // what sensor_node.h reads the battery with
  digitalWrite(PIN_PROBE_POWER, HIGH);
  pinMode(PIN_PROBE, INPUT_PULLDOWN);
  return soil::median(readings, sizeof(readings) / sizeof(readings[0]));
}

// Runs the pump for ms at most and returns how long it ran. Two separate limits end it: the clock,
// and the number of changes of the pin, which holds even if the clock stands still.
uint32_t runPump(uint32_t ms) {
  const uint32_t start = millis();
  bool level = false;
  for (uint32_t changes = 0; changes < ms && millis() - start < ms; changes++) {
    if (changes % 256 == 255 && readBatteryMv() < PUMP_STOP_MV) break;
    level = !level;
    digitalWrite(PIN_PUMP, level);
    delay(1);
  }
  digitalWrite(PIN_PUMP, LOW);
  return millis() - start;
}

void startWatchdog() {
  if (NRF_WDT->RUNSTATUS) return;  // it runs on through a restart by the program
  NRF_WDT->CONFIG = WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos;
  NRF_WDT->CRV = WATCHDOG_S * 32768UL - 1;
  NRF_WDT->RREN = WDT_RREN_RR0_Msk;
  NRF_WDT->TASKS_START = 1;
}

void prepareSensor() {
  digitalWrite(PIN_PUMP, LOW);
  pinMode(PIN_PUMP, OUTPUT);
  digitalWrite(PIN_PUMP, LOW);
  digitalWrite(PIN_PROBE_POWER, HIGH);
  pinMode(PIN_PROBE_POWER, OUTPUT);
  digitalWrite(PIN_PROBE_POWER, HIGH);
  pinMode(PIN_PROBE, INPUT_PULLDOWN);
  startWatchdog();
}

// Lets the time since the last call pass in the ledger, and saves it now and then.
void keepTime() {
  static uint32_t last = millis(), unsavedS = 0;
  const uint32_t seconds = (millis() - last) / 1000;
  last += seconds * 1000;
  planner.pass(seconds);
  unsavedS += seconds;
  if (unsavedS < SAVE_AGE_EVERY_S) return;
  unsavedS = 0;
  if (planner.ledger.doses[0].plannedMs) saveLedger();
}

// Writes the dose down first and gives it only if that worked. Returns whether the pump ran.
bool giveDose(uint32_t ms, float percent) {
  if (ms == 0) return false;
  planner.begin(ms, percent);
  if (!saveLedger()) {
    LOG("Could not write to the flash, so no water\n");
    planner.end(0);
    return false;
  }
  const uint32_t ran = runPump(ms);
  LOG("The pump ran for %lu ms\n", static_cast<unsigned long>(ran));
  planner.end(ran);
  saveLedger();
  return true;
}

void measure(sensorlink::Report& report, float chipC) {
  NRF_WDT->RR[0] = WDT_RR_RR_Reload;
  static bool started = false, wasOn = false;
  const bool on = setting(sensorlink::kSwitchOn) == 1;
  if (!started) {
    loadLedger(planner.ledger);
    wasOn = on;  // a restart is not somebody switching it on
    started = true;
  }
  keepTime();
  const bool justSwitchedOn = on && !wasOn;
  wasOn = on;

  const int32_t dryMv = setting(sensorlink::kDryMv), wetMv = setting(sensorlink::kWetMv);
  const uint16_t mv = measureProbe();
  const bool good = soil::usable(mv, dryMv, wetMv);
  const bool batteryGood = report.batteryMv >= PUMP_START_MV;
  const uint32_t doseS = setting(sensorlink::kWaterSeconds);
  bool watered = false, thirsty = false;

  if (good) {
    const float percent = soil::moisture(mv, dryMv, wetMv);
    int32_t below = setting(sensorlink::kWaterBelowPercent);
    if (below > MOST_BELOW_PERCENT) below = MOST_BELOW_PERCENT;
    if (planner.look(percent)) saveLedger();
    if (justSwitchedOn) planner.forgive();
    const water::Verdict verdict = planner.decide(percent, below, on, batteryGood, doseS);
    if (verdict == water::kWater || (justSwitchedOn && batteryGood)) watered = giveDose(planner.doseMs(doseS), percent);
    // Dry, and this unit is not going to do anything about it soon
    thirsty = !watered && (verdict == water::kSwitchedOff || verdict == water::kStopped || verdict == water::kDayUsed ||
                           verdict == water::kWeakBattery || verdict == water::kWater);
    report.values.add(sensorlink::kSoilMoisture, lroundf(soil::shown(percent) * 10));
  } else {
    planner.unsure();
  }
  const float ml = planner.ranMs24h() / 1000.0f * ML_PER_SECOND * setting(sensorlink::kScale) / 1000.0f;
  report.values.add(sensorlink::kWatering, watered);
  report.values.add(sensorlink::kWaterGivenMl, lroundf(ml));
  if (good) report.values.add(sensorlink::kNeedsWater, thirsty);
  report.values.add(sensorlink::kWaterLow, planner.stopped());
  report.values.add(sensorlink::kSensorFault, !good);
  if (mv != soil::kNoReading) report.values.add(sensorlink::kVoltage, mv);  // for the calibration
  report.values.add(sensorlink::kTemperature, lroundf(chipC * 10));
}

void setup() { beginNode(); }
void loop() { runNode(); }
