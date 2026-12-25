// Runs the sketch itself against a pretend pot, pump, container and flash: tests/run.sh
// A restart is made by starting this program's child again: the flash is kept, the memory is not.
#include <sys/wait.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>

#include "plant_waterer.ino"

uint32_t fakeMs = 0;
bool clockStands = false;
FakeWatchdog fakeWatchdog = {};
Settings settings;

// The world. It is shared with the child processes, so it lives on through a restart.
struct World {
  float moisture;        // of the soil, 0 to 100
  float containerMl;
  double pumpMs;         // how long the pump has turned in all
  bool probeInAir, probeBroken, hoseOff, flashBroken, d0PulledUp;
  uint16_t battery;
  uint8_t flash[512];
  size_t flashSize;
  int failures;
};
#include <sys/mman.h>
static World* w;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); w->failures++; } } while (0)

static uint8_t pumpPin = LOW, probePin = HIGH;
static uint32_t sinceChange = 1000;
static uint32_t crashAfterMs = 0;  // while the pump runs
static double pumpHere = 0;

void digitalWrite(uint8_t pin, uint8_t level) {
  if (pin == PIN_PROBE_POWER) probePin = level;
  if (pin != PIN_PUMP) return;
  if (level != pumpPin) sinceChange = 0;
  pumpPin = level;
}
// The capacitor lets the pump run only while the pin keeps changing.
void delay(uint32_t ms) {
  if (!clockStands) fakeMs += ms;
  for (uint32_t i = 0; i < ms; i++) {
    if (sinceChange++ < 150) {
      w->pumpMs++;
      pumpHere++;
      const float ml = w->containerMl < 0.014f ? 0 : 0.014f;
      w->containerMl -= ml;
      if (!w->hoseOff) w->moisture += ml * 0.08f;
      if (crashAfterMs && pumpHere >= crashAfterMs) _exit(0);
    }
  }
}
uint32_t analogRead(uint8_t) {
  if (probePin == HIGH) return w->d0PulledUp ? 2200 : 0;
  if (w->probeBroken) return 0;
  const float mv = w->probeInAir ? 2750 : 2500 - 12 * w->moisture;
  return static_cast<uint32_t>(mv * 3755 / 3300);
}
uint16_t readBatteryMv() { return w->battery; }
bool readFile(const char*, void* data, size_t size) {
  if (w->flashSize != size) return false;
  memcpy(data, w->flash, size);
  return true;
}
bool writeFile(const char*, const void* data, size_t size) {
  if (w->flashBroken || size > sizeof(w->flash)) return false;
  memcpy(w->flash, data, size);
  w->flashSize = size;
  return true;
}

static sensorlink::Report report;
static int32_t said(uint8_t code) { return report.values.get(code, -1); }
static void look() {
  report = sensorlink::Report();
  report.batteryMv = w->battery;
  measure(report, 25);
}
static void set(uint8_t code, int32_t value) { CHECK(settings.product.change(code, value)); }
static void hours(float h, float dryingPerHour = 0) {
  for (int i = 0; i < h * 2; i++) {
    fakeMs += 1800000;
    w->moisture -= dryingPerHour / 2;
    look();
  }
}

// Runs one life of the unit, from power-up to the next restart.
template <typename Life>
static void life(bool on, Life live) {
  fflush(stdout);
  const pid_t child = fork();
  if (child == 0) {
    for (const sensorlink::Item& item : PRODUCT_SETTINGS) settings.product.add(item.code, item.value);
    set(sensorlink::kSwitchOn, on);
    prepareSensor();
    live();
    fflush(stdout);
    _exit(0);
  }
  int status = 0;
  waitpid(child, &status, 0);
  CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
}
static void fresh(float moisture) {
  const int failures = w->failures;
  *w = World();
  w->failures = failures;
  w->moisture = moisture;
  w->containerMl = 100000;
  w->battery = 3900;
}
// Pump time that the limits allow, with 0.2 s for the capacitor of each dose
static bool within(double ms, double planned) { return ms <= planned + 200 * (planned / 10000 + 1); }

int main() {
  w = static_cast<World*>(mmap(nullptr, sizeof(World), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0));

  // Switched off at first: dry soil gets a warning and no water.
  fresh(20);
  life(false, [] { hours(30); CHECK(said(sensorlink::kNeedsWater) == 1); });
  CHECK(w->pumpMs == 0);

  // Wet soil: no water. Dry soil: one dose, after two readings, and only then.
  fresh(50);
  life(true, [] { hours(30); CHECK(said(sensorlink::kNeedsWater) == 0); });
  CHECK(w->pumpMs == 0);
  fresh(28);
  life(true, [] {
    look();
    CHECK(w->pumpMs == 0 && said(sensorlink::kWatering) == 0);
    hours(0.5);
    CHECK(said(sensorlink::kWatering) == 1 && said(sensorlink::kWaterGivenMl) >= 138 && said(sensorlink::kWaterGivenMl) <= 142);
    CHECK(within(w->pumpMs, 10000) && w->pumpMs > 9500);
    hours(24);
    CHECK(within(w->pumpMs, 10000) && said(sensorlink::kWatering) == 0 && said(sensorlink::kWaterLow) == 0);
  });

  // A month in a thirsty pot: it stays alive, and every day keeps the limit.
  fresh(40);
  life(true, [] {
    double day[48] = {};
    for (int i = 0; i < 48 * 30; i++) {
      hours(0.5, 0.7f);
      const double before = day[i % 48];
      day[i % 48] = w->pumpMs;
      CHECK(within(w->pumpMs - before, MOST_DAY_S * 1000));
      if (i > 100) CHECK(w->moisture > 25 && w->moisture < 50);
    }
    CHECK(w->pumpMs > 100000);
  });

  // The hose fell off, or the container is empty: two doses, then it stops and says so.
  for (int empty = 0; empty < 2; empty++) {
    fresh(20);
    w->hoseOff = !empty;
    if (empty) w->containerMl = 0;
    life(true, [] {
      hours(240);
      CHECK(within(w->pumpMs, 20000) && said(sensorlink::kWaterLow) == 1 && said(sensorlink::kNeedsWater) == 1);
    });
    // A restart does not make it try again.
    life(true, [] { hours(240); CHECK(within(w->pumpMs, 20000) && said(sensorlink::kWaterLow) == 1); });
    // Repaired, and watered by hand: it goes on.
    w->hoseOff = false;
    w->containerMl = 100000;
    w->moisture = 45;
    life(true, [] {
      hours(1);
      CHECK(said(sensorlink::kWaterLow) == 0);
      const double before = w->pumpMs;
      hours(48, 0.7f);
      CHECK(w->pumpMs > before);
    });
  }

  // Broken probe, probe in the air, D0 pin not cut, calibration the wrong way round: never any water.
  for (int kind = 0; kind < 4; kind++) {
    fresh(10);
    w->probeBroken = kind == 0;
    w->probeInAir = kind == 1;
    w->d0PulledUp = kind == 2;
    life(true, [kind] {
      if (kind == 3) { set(sensorlink::kDryMv, 1300); set(sensorlink::kWetMv, 2500); }
      hours(100);
      CHECK(said(sensorlink::kSensorFault) == 1 && said(sensorlink::kSoilMoisture) == -1);
      set(sensorlink::kSwitchOn, 0);
      hours(1);
      set(sensorlink::kSwitchOn, 1);  // not even as a test
      hours(1);
    });
    CHECK(w->pumpMs == 0);
  }

  // The longest dose anybody can set is cut to the built-in limits.
  fresh(5);
  w->hoseOff = true;
  life(true, [] {
    set(sensorlink::kWaterSeconds, 3600);
    look();
    hours(0.5);
    CHECK(within(w->pumpMs, MOST_DOSE_S * 1000));
    // Switching it off and on again and again gives test doses, but not past the day's limit.
    for (int i = 0; i < 40; i++) {
      set(sensorlink::kSwitchOn, 0);
      look();
      set(sensorlink::kSwitchOn, 1);
      look();
    }
    CHECK(within(w->pumpMs, MOST_DAY_S * 1000));
  });
  const double before = w->pumpMs;
  life(true, [] { hours(20); });
  CHECK(w->pumpMs == before);

  // It crashes 3 s into every dose, starts again and lives an hour and a half each time.
  fresh(5);
  w->hoseOff = true;
  for (int i = 0; i < 100; i++) life(true, [] { crashAfterMs = 3000; look(); hours(1.5); });
  CHECK(within(w->pumpMs, 6 * 3000));
  // It restarts every few minutes for a long time: hardly anything is given, never past the limit.
  fresh(5);
  for (int i = 0; i < 300; i++) life(true, [] { look(); fakeMs += 60000; look(); fakeMs += 60000; look(); });
  CHECK(within(w->pumpMs, 10000));

  // A flash that can't be written, or a weak battery: no water.
  fresh(5);
  w->flashBroken = true;
  life(true, [] { hours(100); });
  CHECK(w->pumpMs == 0);
  fresh(5);
  w->battery = 3580;
  life(true, [] { hours(100); CHECK(said(sensorlink::kNeedsWater) == 1); });
  CHECK(w->pumpMs == 0);

  // The battery sags under the pump's load: the dose ends early, and counts in full.
  fresh(5);
  life(true, [] {
    look();
    fakeMs += 1800000;
    report = sensorlink::Report();
    report.batteryMv = 3900;
    w->battery = 3200;
    measure(report, 25);
    CHECK(w->pumpMs > 0 && w->pumpMs < 600 && planner.plannedMs24h() == 10000);
  });

  // The clock stands still while the pump runs: the count ends the dose.
  fresh(5);
  life(true, [] {
    hours(0.5);
    clockStands = true;
    runPump(10000);
  });
  CHECK(within(w->pumpMs, 10000));

  // The program hangs with the pin high or low: the capacitor ends it.
  for (int level = 0; level < 2; level++) {
    fresh(5);
    life(true, [level] { digitalWrite(PIN_PUMP, !level); digitalWrite(PIN_PUMP, level); delay(100000); });
    CHECK(w->pumpMs <= 200);
  }

  // Everything fits in one report.
  fresh(28);
  life(true, [] { hours(1); CHECK(report.values.count == 8); });

  std::printf(w->failures ? "%d checks failed\n" : "Plant waterer: all checks passed\n", w->failures);
  return w->failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
