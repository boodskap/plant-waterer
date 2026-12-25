// Stands in for the shared sensor_node.h: settings, one file in the flash, and no radio.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

#define LOG(...) do {} while (0)
struct Settings { sensorlink::Items<sensorlink::kMaxSettings> product; };
extern Settings settings;
bool readFile(const char* name, void* data, size_t size);
bool writeFile(const char* name, const void* data, size_t size);
uint16_t readBatteryMv();
inline int32_t setting(uint8_t code) { return settings.product.get(code, 0); }
inline void beginNode() {}
inline void runNode() {}
