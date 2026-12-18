#pragma once

#include "PluginManager.h"
#include "plugins/ChristmasCommon.h"
#include "timing.h"

// A Christmas tree: a pulsing star that sparkles, a garland of running lights, baubles
// twinkling each at its own pace, light snow behind.
class ChristmasTreePlugin : public Plugin
{
private:
  NonBlockingDelay timer;
  christmas::TreeArt tree;
  unsigned long start = 0;

public:
  void setup() override;
  void loop() override;
  const char *getName() const override;
  bool isAvailable() const override;
};
