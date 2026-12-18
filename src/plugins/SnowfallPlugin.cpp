#include "plugins/SnowfallPlugin.h"
#include <math.h>

using christmas::kSize;
using christmas::plot;

namespace
{
// snow a landed flake adds to its column, in rows
constexpr float kLayer = 0.25f;
// a column higher than its neighbor by this much slides onto it
constexpr float kSlope = 1.0f;
// the pile melts once it is this high on average, this fast per frame
constexpr float kMeltAt = 3.0f;
constexpr float kMeltRate = 0.02f;
constexpr float kPile = 70.0f;
constexpr uint8_t kGlitterChance = 8; // percent of the frames
constexpr float kGlitter = 170.0f;
} // namespace

void SnowfallPlugin::setup()
{
  Screen.clear();
  for (uint8_t i = 0; i < kFlakes; i++)
  {
    christmas::newFlake(flakes[i], true);
  }
  for (uint8_t x = 0; x < kSize; x++)
  {
    pile[x] = 0.0f;
  }
  melting = false;
  start = millis();
}

void SnowfallPlugin::loop()
{
  if (!timer.isReady(christmas::kFrameMs))
  {
    return;
  }

  Screen.clear();
  const float t = static_cast<float>(millis() - start) / 1000.0f;
  drawPile();
  for (uint8_t i = 0; i < kFlakes; i++)
  {
    christmas::Flake &flake = flakes[i];
    flake.y += flake.speed;
    const int x = christmas::flakeColumn(flake, t);
    const int y = static_cast<int>(floorf(flake.y));
    if (y >= kSize - static_cast<int>(ceilf(pile[x])))
    {
      if (!melting)
      {
        pile[x] += kLayer;
      }
      christmas::newFlake(flake, false);
    }
    else if (y >= 0)
    {
      plot(x, y, flake.brightness);
    }
  }
  settle();
}

void SnowfallPlugin::drawPile()
{
  for (uint8_t x = 0; x < kSize; x++)
  {
    const int full = static_cast<int>(pile[x]);
    for (int row = 0; row < full; row++)
    {
      plot(x, kSize - 1 - row, kPile);
    }
    plot(x, kSize - 1 - full, kPile * (pile[x] - full));
  }
  // now and then a grain of the pile shines
  const uint8_t x = random(0, kSize);
  if (random(0, 100) < kGlitterChance && pile[x] >= 1.0f)
  {
    plot(x, kSize - 1 - random(0, static_cast<int>(pile[x])), kGlitter);
  }
}

void SnowfallPlugin::settle()
{
  float total = 0.0f;
  for (int x = 0; x < kSize; x++)
  {
    for (int neighbor = x - 1; neighbor <= x + 1; neighbor += 2)
    {
      if (neighbor >= 0 && neighbor < kSize)
      {
        const float step = pile[x] - pile[neighbor];
        if (step > kSlope)
        {
          pile[x] -= step / 4.0f;
          pile[neighbor] += step / 4.0f;
        }
      }
    }
  }
  for (uint8_t x = 0; x < kSize; x++)
  {
    total += pile[x];
  }
  if (total / kSize >= kMeltAt)
  {
    melting = true;
  }
  if (melting)
  {
    bool left = false;
    for (uint8_t x = 0; x < kSize; x++)
    {
      pile[x] = max(0.0f, pile[x] - kMeltRate);
      left = left || pile[x] > 0.0f;
    }
    melting = left;
  }
}

const char *SnowfallPlugin::getName() const
{
  return "Snowfall";
}

bool SnowfallPlugin::isAvailable() const
{
  // only from the first Sunday of Advent to Epiphany
  return christmas::isSeason(christmas::Season::Christmas);
}
