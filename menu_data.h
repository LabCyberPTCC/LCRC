#pragma once

#include <stdint.h>
#include "distri.h"

struct IrSignal {
  const char* label;
  uint32_t code;
  int8_t level;
  int8_t delta;
};

struct DeviceMenu {
  const char* name;
  const IrSignal* signals;
  uint8_t signalCount;
  uint8_t maxLevel;
};

const IrSignal FAN_SIGNALS[] = {
  {"Off", fan_off, 0, 0},
  {"1", fan_1, 1, 0},
  {"2", fan_2, 2, 0},
  {"3", fan_3, 3, 0},
  {"Auto", fan_auto, 4, 0},
};

const IrSignal LIGHT_SIGNALS[] = {
  {"- All", lights_minus, -1, -1},
  {"+ All", lights_plus, -1, 1},
  {"- L1", light_1_minus, -1, -1},
  {"+ L1", light_1_plus, -1, 1},
  {"- L2", light_2_minus, -1, -1},
  {"+ L2", light_2_plus, -1, 1},
};

const IrSignal HEAT_SIGNALS[] = {
  {"+3", temp_p3, -1, 3},
  {"+2", temp_p2, -1, 2},
  {"+1", temp_p1, -1, 1},
  {"0", temp_0, 3, 0},
  {"-1", temp_m1, -1, -1},
  {"-2", temp_m2, -1, -2},
  {"-3", temp_m3, -1, -3},
};

const IrSignal STORE_SIGNALS[] = {
  {"All up", stores_up, -1, 1},
  {"All down", stores_down, -1, -1},
  {"1 up", store_1_up, -1, 1},
  {"1 down", store_1_down, -1, -1},
  {"2 up", store_2_up, -1, 1},
  {"2 down", store_2_down, -1, -1},
};

const DeviceMenu DEVICES[] = {
  {"Fans", FAN_SIGNALS, sizeof(FAN_SIGNALS) / sizeof(FAN_SIGNALS[0]), 4},
  {"Lights", LIGHT_SIGNALS, sizeof(LIGHT_SIGNALS) / sizeof(LIGHT_SIGNALS[0]), 5},
  {"Heat", HEAT_SIGNALS, sizeof(HEAT_SIGNALS) / sizeof(HEAT_SIGNALS[0]), 6},
  {"Stores", STORE_SIGNALS, sizeof(STORE_SIGNALS) / sizeof(STORE_SIGNALS[0]), 2},
};

constexpr uint8_t DEVICE_COUNT = sizeof(DEVICES) / sizeof(DEVICES[0]);
