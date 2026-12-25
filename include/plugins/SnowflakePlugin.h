#pragma once

#include "PluginManager.h"
#include "plugins/ChristmasCommon.h"
#include "timing.h"

// A snowflake grows from the center, sparkles and fades, then another one: never twice
// the same.
class SnowflakePlugin : public Plugin
{
private:
  static constexpr uint8_t kNone = 255;
  NonBlockingDelay timer;
  // distance from the center (in 1/16 LED) of every LED of the snowflake, kNone if not part
  uint8_t crystal[christmas::kSize * christmas::kSize];
  uint8_t twinkleSeed = 0;
  unsigned long start = 0;
  unsigned long cycleStart = 0;

  void grow();
  void add(int a, int b);

public:
  void setup() override;
  void loop() override;
  const char *getName() const override;
  bool isAvailable() const override;
};
