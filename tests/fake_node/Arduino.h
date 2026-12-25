// Just enough of Arduino to run the sketch on a computer. The test moves the clock.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { LOW, HIGH, INPUT, OUTPUT, INPUT_PULLDOWN, D0 = 0, D6 = 6, D7 = 7, AR_INTERNAL, AR_INTERNAL_3_0 };
inline void pinMode(uint8_t, uint8_t) {}
inline void analogReference(int) {}
extern uint32_t fakeMs;
extern bool clockStands;
inline uint32_t millis() { return fakeMs; }
void delay(uint32_t ms);
void digitalWrite(uint8_t pin, uint8_t level);
uint32_t analogRead(uint8_t pin);
inline uint32_t analogReadVDD() { return 3755; }

struct FakeWatchdog { uint32_t CONFIG, CRV, RREN, TASKS_START, RUNSTATUS, RR[8]; };
extern FakeWatchdog fakeWatchdog;
#define NRF_WDT (&fakeWatchdog)
enum { WDT_CONFIG_SLEEP_Run = 1, WDT_CONFIG_SLEEP_Pos = 0, WDT_RREN_RR0_Msk = 1, WDT_RR_RR_Reload = 0x6E524635 };
