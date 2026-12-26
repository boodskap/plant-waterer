// Settings built into the plant waterer. The parts marked SAME must match the receiver's config.h.
// The same program goes on every sensor: what differs from pot to pot (the link, the LoRaWAN
// keys and so on) is set over USB or by radio, and kept on the sensor.
#pragma once
#include <stdint.h>

#include "sensor_link.h"

// SAME: the key that every sensor starts with. It is public, so anybody could pose as your sensor with it.
// You need not change it here: give each sensor the key of your home over USB, which the receiver shows
// under "Add a sensor" on its page. For many units it can be quicker to put your own 16 numbers here.
constexpr uint8_t LINK_KEY[16] = {0x31, 0x9C, 0x47, 0xE0, 0x5B, 0x12, 0xAA, 0x6D,
                                  0x84, 0x3F, 0xC1, 0x70, 0x2E, 0xD9, 0x56, 0x0B};
// SAME: radio settings for the home receiver, inside India's licence-exempt 865-868 MHz band.
constexpr uint32_t LORA_HZ = 865402500;
constexpr uint32_t LORA_BANDWIDTH_HZ = 125000;
constexpr uint8_t LORA_SPREADING = 9;
constexpr uint8_t LORA_CODING = 7;
constexpr uint8_t LORA_SYNC = 0x12;
constexpr uint16_t LORA_PREAMBLE = 12;

constexpr uint32_t ANSWER_WAIT_MS = 1200;  // how long to listen for the receiver's answer

constexpr int8_t POWER_START_DBM = 14;
constexpr int8_t POWER_MIN_DBM = 2;
constexpr int8_t POWER_MAX_DBM = 20;

// LoRaWAN region: IN865, EU868, US915, AU915, AS923, AS923_2, AS923_3, AS923_4, KR920 or CN470.
// US915 and AU915 usually need sub-band 2, CN470 sub-band 1, the others 0.
#define LORAWAN_REGION IN865
constexpr uint8_t LORAWAN_SUB_BAND = 0;
constexpr uint8_t LORAWAN_PORT = 1;
// The Things Network allows 30 s of sending a day, which is 1250 ms an hour.
constexpr uint32_t LORAWAN_AIRTIME_MS_PER_HOUR = 1250;

// What this product is, and its settings with their first values. They can be changed on the
// receiver's web page, from the LoRaWAN gateway and over USB.
constexpr sensorlink::ProductCode PRODUCT = sensorlink::kWateringProduct;
constexpr const char* PRODUCT_NAME = "Watering";
static const sensorlink::Item PRODUCT_SETTINGS[] = {
    {sensorlink::kPeriodS, 1800},
    // Automatic watering starts switched off, so that nothing flows before you have calibrated it.
    // Switching it on by radio also gives one dose, as a test.
    {sensorlink::kSwitchOn, 0},
    {sensorlink::kWaterBelowPercent, 30},  // 0 never waters
    {sensorlink::kWaterSeconds, 10},       // one dose, never more than MOST_DOSE_S
    // The probe's voltage in dry and in wet soil. These are only a rough start: every probe and
    // every soil differs, so set both for each unit. The README says how.
    {sensorlink::kDryMv, 2500},
    {sensorlink::kWetMv, 1300},
    {sensorlink::kScale, 1000},  // corrects ML_PER_SECOND after you have measured a dose
};

// The pump's rough flow at battery voltage, lifting about 40 cm. An estimate: measure yours.
constexpr uint32_t ML_PER_SECOND = 14;

// Limits that no setting can pass. Change them only together with the size of the container.
constexpr uint32_t MOST_DOSE_S = 30;     // the longest single run of the pump
constexpr uint32_t MOST_DAY_S = 60;      // all runs in 24 hours together
constexpr uint32_t SOAK_S = 3600;        // least time between two doses, for the water to spread
constexpr int32_t MOST_BELOW_PERCENT = 80;
constexpr uint16_t PUMP_START_MV = 3600;  // no dose below this battery voltage
constexpr uint16_t PUMP_STOP_MV = 3300;   // a running pump stops below this

// Battery limits for a 3.7 V lithium cell
constexpr uint16_t BATTERY_SAVE_MV = 3550;    // below this, report hourly
constexpr uint16_t BATTERY_STOP_MV = 3300;    // below this, stop measuring and wait for sun
constexpr uint16_t BATTERY_SAVE_PERIOD_S = 3600;
