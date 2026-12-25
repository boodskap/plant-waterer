// Runs on a computer: tests/run.sh
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "soil_math.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)
static bool near(float a, float b, float by) { return std::fabs(a - b) <= by; }

int main() {
  uint16_t a[] = {1810, 3000, 1812, 1811, 400};
  CHECK(soil::median(a, 5) == 1811);
  CHECK(soil::median(a, 0) == soil::kNoReading);
  uint16_t b[] = {1810, soil::kNoReading, soil::kNoReading};
  CHECK(soil::median(b, 3) == soil::kNoReading);

  CHECK(near(soil::probeMv(2048, 3755), 1800, 1));
  CHECK(near(soil::probeMv(1843, 3380), 1800, 1));
  CHECK(soil::probeMv(10, 3755) == soil::kNoReading);
  CHECK(soil::probeMv(3755, 3755) == soil::kNoReading);
  CHECK(soil::probeMv(2048, 0) == soil::kNoReading);
  CHECK(!soil::pulledUp(100, 3755));
  CHECK(soil::pulledUp(3755 * 11 / 21, 3755));

  CHECK(near(soil::moisture(1900, 2500, 1300), 50.0f, 0.01f));
  CHECK(soil::moisture(2600, 2500, 1300) < 0);
  CHECK(soil::shown(-8) == 0.0f && soil::shown(120) == 100.0f && soil::shown(42) == 42.0f);

  CHECK(soil::usable(1900, 2500, 1300));
  CHECK(soil::usable(2650, 2500, 1300));
  CHECK(!soil::usable(2651, 2500, 1300));  // in the air
  CHECK(!soil::usable(soil::kNoReading, 2500, 1300));
  CHECK(!soil::usable(1900, 1300, 2500));  // set the wrong way round
  CHECK(!soil::usable(1900, 1900, 1900));

  std::printf(failures ? "%d checks failed\n" : "Soil arithmetic: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
