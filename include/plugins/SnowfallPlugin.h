#pragma once

#include "PluginManager.h"
#include "plugins/ChristmasCommon.h"
#include "timing.h"

// Snow falling, flakes near (fast, bright) and far (slow, dim); it piles up at the bottom,
// glitters, and melts away now and then.
class SnowfallPlugin : public Plugin
{
private:
  static constexpr uint8_t kFlakes = 18;
  NonBlockingDelay timer;
  christmas::Flake flakes[kFlakes];
  // the snow on the ground of every column, in rows
  float pile[christmas::kSize];
  bool melting = false;
  unsigned long start = 0;

  void drawPile();
  void settle();

public:
  void setup() override;
  void loop() override;
  const char *getName() const override;
  bool isAvailable() const override;
};
