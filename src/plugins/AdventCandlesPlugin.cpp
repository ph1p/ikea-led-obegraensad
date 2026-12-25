#include "plugins/AdventCandlesPlugin.h"
#include <math.h>
#include <time.h>

using christmas::kSize;
using christmas::plot;

namespace
{
constexpr uint8_t kCandleX[] = {1, 5, 9, 13};
constexpr int kCandleBottom = 13;
constexpr int kCandleHeight = 8;
constexpr uint8_t kBerries[] = {2, 6, 9, 13};
constexpr float kWaxLeft = 80.0f;
constexpr float kWaxRight = 55.0f;
constexpr float kLeaves = 45.0f;
constexpr float kLeavesLow = 25.0f;
constexpr float kBerry = 140.0f;
constexpr float kFlickerLow = 0.45f;
constexpr float kFlickerStep = 0.2f;
constexpr float kFlameSide = 0.85f;
constexpr float kTip = 170.0f;
constexpr float kFlareAt = 0.85f;
constexpr float kFlare = 60.0f;
constexpr float kGlow = 35.0f;
constexpr uint8_t kSwayChance = 15; // percent of the frames
// the date is read again every 10 s
constexpr unsigned long kDateMs = 10000;

// day of the year (from 0) and day of the week (0: Sunday) of a date
void yearDay(int year, int month, int day, int &yday, int &wday)
{
  struct tm date = {};
  date.tm_year = year;
  date.tm_mon = month;
  date.tm_mday = day;
  date.tm_hour = 12;
  mktime(&date);
  yday = date.tm_yday;
  wday = date.tm_wday;
}
} // namespace

uint8_t AdventCandlesPlugin::candlesLit(int year, int month, int day)
{
  int today = 0;
  int weekday = 0;
  int christmas = 0;
  int christmasWeekday = 0;
  yearDay(year, month, day, today, weekday);
  yearDay(year, 11, 25, christmas, christmasWeekday);
  // the fourth Sunday of Advent is the last Sunday before Christmas, the first three weeks
  // earlier
  const int fourth = christmas - (christmasWeekday == 0 ? 7 : christmasWeekday);
  const int first = fourth - 21;
  if (today >= first && today < christmas)
  {
    return (today - first) / 7 + 1;
  }
  return kCandles;
}

void AdventCandlesPlugin::setup()
{
  Screen.clear();
  for (uint8_t i = 0; i < kCandles; i++)
  {
    flames[i] = christmas::randomFloat(0.6f, 1.0f);
    tips[i] = 0;
  }
  dateTimer.forceReady();
  start = millis();
}

void AdventCandlesPlugin::loop()
{
  if (!timer.isReady(christmas::kFrameMs))
  {
    return;
  }

  if (dateTimer.isReady(kDateMs))
  {
    struct tm now;
    lit = getSyncedLocalTime(now) ? candlesLit(now.tm_year, now.tm_mon, now.tm_mday) : kCandles;
  }

  Screen.clear();
  drawWreath(static_cast<float>(millis() - start) / 1000.0f);
  for (uint8_t i = 0; i < kCandles; i++)
  {
    const bool burning = i < lit;
    // the candles lit first burnt down the most
    const int top = kCandleBottom - kCandleHeight + 1 + (burning ? lit - i : 0);
    for (int y = top; y <= kCandleBottom; y++)
    {
      plot(kCandleX[i], y, kWaxLeft);
      plot(kCandleX[i] + 1, y, kWaxRight);
    }
    if (burning)
    {
      drawFlame(i, kCandleX[i], top);
    }
  }
}

void AdventCandlesPlugin::drawWreath(float t)
{
  for (int x = 0; x < kSize; x++)
  {
    plot(x, kSize - 2, kLeaves);
    if (x > 0 && x < kSize - 1)
    {
      plot(x, kSize - 1, kLeavesLow);
    }
  }
  for (uint8_t i = 0; i < sizeof(kBerries); i++)
  {
    plot(kBerries[i], kSize - 2, kBerry * (0.6f + 0.4f * sinf(t * 1.5f + i)));
  }
}

void AdventCandlesPlugin::drawFlame(uint8_t index, int x, int top)
{
  const float light = constrain(flames[index] + christmas::randomFloat(-kFlickerStep, kFlickerStep),
                                kFlickerLow,
                                1.0f);
  flames[index] = light;
  if (random(0, 100) < kSwayChance)
  {
    tips[index] = 1 - tips[index];
  }
  const int tip = x + tips[index];
  plot(x, top - 1, 255.0f * light);
  plot(x + 1, top - 1, 255.0f * light * kFlameSide);
  plot(tip, top - 2, kTip * light);
  if (light > kFlareAt)
  {
    plot(tip, top - 3, kFlare * light);
  }
  plot(x - 1, top - 1, kGlow * light);
  plot(x + 2, top - 1, kGlow * light);
}

const char *AdventCandlesPlugin::getName() const
{
  return "Advent Candles";
}

bool AdventCandlesPlugin::isAvailable() const
{
  // only from the first Sunday of Advent to Christmas Day
  return christmas::isSeason(christmas::Season::Advent);
}
