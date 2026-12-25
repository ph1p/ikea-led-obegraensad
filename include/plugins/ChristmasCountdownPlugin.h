#pragma once

#include "PluginManager.h"
#include "plugins/ChristmasCommon.h"
#include "timing.h"

// The days until Christmas, large, under light snow; the tree on Christmas Day. Without
// network time it shows "--".
class ChristmasCountdownPlugin : public Plugin
{
private:
  NonBlockingDelay timer;
  NonBlockingDelay dateTimer;
  christmas::LightSnow snow;
  christmas::TreeArt tree;
  // -1: no network time yet
  int days = -1;
  unsigned long start = 0;

  void drawText(const char *text);

public:
  // the days from a day until the next Christmas, 0 on Christmas Day (struct tm: years since
  // 1900, months from 0)
  static int daysToChristmas(int year, int month, int day);

  void setup() override;
  void loop() override;
  const char *getName() const override;
  bool isAvailable() const override;
};
