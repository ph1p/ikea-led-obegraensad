#include "plugins/ChristmasCountdownPlugin.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

using christmas::kSize;
using christmas::plot;

namespace
{
// a 3x5 font, every row of a glyph as 3 bits
constexpr uint8_t kGlyphs[11][5] = {
    {7, 5, 5, 5, 7}, // 0
    {2, 6, 2, 2, 7}, // 1
    {7, 1, 7, 4, 7}, // 2
    {7, 1, 7, 1, 7}, // 3
    {5, 5, 7, 1, 1}, // 4
    {7, 4, 7, 1, 7}, // 5
    {7, 4, 7, 5, 7}, // 6
    {7, 1, 2, 2, 2}, // 7
    {7, 5, 7, 5, 7}, // 8
    {7, 5, 7, 1, 7}, // 9
    {0, 0, 7, 0, 0}, // -
};
constexpr int kTop = 1;
constexpr float kDigit = 230.0f;
constexpr float kGround = 40.0f;
constexpr unsigned long kDateMs = 10000;

time_t noonOf(int year, int month, int day)
{
  struct tm date = {};
  date.tm_year = year;
  date.tm_mon = month;
  date.tm_mday = day;
  date.tm_hour = 12;
  return mktime(&date);
}
} // namespace

int ChristmasCountdownPlugin::daysToChristmas(int year, int month, int day)
{
  const time_t today = noonOf(year, month, day);
  time_t christmas = noonOf(year, 11, 25);
  if (today > christmas)
  {
    christmas = noonOf(year + 1, 11, 25);
  }
  // noon to noon: a change of the daylight saving time moves it by one hour at most
  return static_cast<int>(lround(difftime(christmas, today) / 86400.0));
}

void ChristmasCountdownPlugin::setup()
{
  Screen.clear();
  snow.setup(7, 0.3f);
  tree.setup();
  dateTimer.forceReady();
  start = millis();
}

void ChristmasCountdownPlugin::loop()
{
  if (!timer.isReady(christmas::kFrameMs))
  {
    return;
  }

  if (dateTimer.isReady(kDateMs))
  {
    struct tm now;
    days = getSyncedLocalTime(now) ? daysToChristmas(now.tm_year, now.tm_mon, now.tm_mday) : -1;
  }

  Screen.clear();
  const float t = static_cast<float>(millis() - start) / 1000.0f;
  if (days == 0)
  {
    tree.draw(t);
    return;
  }
  char text[12];
  if (days < 0)
  {
    strcpy(text, "--");
  }
  else
  {
    snprintf(text, sizeof(text), "%d", days);
  }
  drawText(text);
  for (int x = 0; x < kSize; x++)
  {
    plot(x, kSize - 1, kGround);
  }
  snow.draw(t);
}

// up to two characters twice as wide: three must fit in 16 columns; always twice as high
void ChristmasCountdownPlugin::drawText(const char *text)
{
  const int length = strlen(text);
  const int scale = length <= 2 ? 2 : 1;
  const int width = length * 3 * scale + (length - 1) * scale;
  const int left = (kSize - width) / 2;
  for (int position = 0; position < length; position++)
  {
    const char character = text[position];
    const uint8_t *glyph = kGlyphs[character == '-' ? 10 : character - '0'];
    const int x0 = left + position * (3 * scale + scale);
    for (int row = 0; row < 5; row++)
    {
      for (int column = 0; column < 3; column++)
      {
        if (!(glyph[row] & (4 >> column)))
        {
          continue;
        }
        for (int dx = 0; dx < scale; dx++)
        {
          plot(x0 + column * scale + dx, kTop + row * 2, kDigit);
          plot(x0 + column * scale + dx, kTop + row * 2 + 1, kDigit);
        }
      }
    }
  }
}

const char *ChristmasCountdownPlugin::getName() const
{
  return "Christmas Countdown";
}

bool ChristmasCountdownPlugin::isAvailable() const
{
  // only from the first Sunday of Advent to Christmas Day
  return christmas::isSeason(christmas::Season::Advent);
}
