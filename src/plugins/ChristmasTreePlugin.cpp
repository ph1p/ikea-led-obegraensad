#include "plugins/ChristmasTreePlugin.h"

void ChristmasTreePlugin::setup()
{
  Screen.clear();
  tree.setup();
  start = millis();
}

void ChristmasTreePlugin::loop()
{
  if (!timer.isReady(christmas::kFrameMs))
  {
    return;
  }

  Screen.clear();
  tree.draw(static_cast<float>(millis() - start) / 1000.0f);
}

const char *ChristmasTreePlugin::getName() const
{
  return "Christmas Tree";
}

bool ChristmasTreePlugin::isAvailable() const
{
  // only from the first Sunday of Advent to Epiphany
  return christmas::isSeason(christmas::Season::Christmas);
}
