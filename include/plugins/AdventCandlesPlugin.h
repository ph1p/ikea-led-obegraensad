#pragma once

#include "PluginManager.h"
#include "plugins/ChristmasCommon.h"
#include "timing.h"

// The Advent wreath: one more candle lit every Sunday of Advent, the first ones lit burnt
// down the most, flickering flames. Out of Advent (or without network time) all of them burn.
class AdventCandlesPlugin : public Plugin
{
private:
  static constexpr uint8_t kCandles = 4;
  NonBlockingDelay timer;
  NonBlockingDelay dateTimer;
  float flames[kCandles];
  uint8_t tips[kCandles];
  uint8_t lit = kCandles;
  unsigned long start = 0;

  void drawWreath(float t);
  void drawFlame(uint8_t index, int x, int top);

public:
  // the candles lit on a day (struct tm: years since 1900, months from 0)
  static uint8_t candlesLit(int year, int month, int day);

  void setup() override;
  void loop() override;
  const char *getName() const override;
  bool isAvailable() const override;
};
