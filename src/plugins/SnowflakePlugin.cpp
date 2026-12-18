#include "plugins/SnowflakePlugin.h"
#include <math.h>

using christmas::kSize;
using christmas::plot;

namespace
{
constexpr int kCenter = 7;
constexpr int kMaxRadius = 7;
// seconds: growing, shining, fading, dark
constexpr float kGrow = 3.0f;
constexpr float kShine = 5.0f;
constexpr float kFade = 1.5f;
constexpr float kPause = 0.5f;
constexpr float kCycle = kGrow + kShine + kFade + kPause;
constexpr float kTwinkle = 3.0f;
constexpr float kShineLow = 150.0f;
constexpr float kShineHigh = 105.0f;
} // namespace

void SnowflakePlugin::setup()
{
  Screen.clear();
  start = millis();
  cycleStart = start;
  grow();
}

// one LED of the eighth (0 <= b <= a) and its seven mirrors
void SnowflakePlugin::add(int a, int b)
{
  const int points[8][2] = {{a, b}, {b, a}, {-a, b}, {-b, a}, {a, -b}, {b, -a}, {-a, -b}, {-b, -a}};
  const uint8_t distance = static_cast<uint8_t>(sqrtf(static_cast<float>(a * a + b * b)) * 16.0f);
  for (const auto &point : points)
  {
    const int x = kCenter + point[0];
    const int y = kCenter + point[1];
    if (x >= 0 && y >= 0 && x < kSize && y < kSize)
    {
      crystal[y * kSize + x] = distance;
    }
  }
}

// a random snowflake with the eight symmetries of the square: the arm on the axis with one
// or two short side branches (apart, so that the gaps show), a shorter arm on the diagonal
// ending in a fork
void SnowflakePlugin::grow()
{
  for (auto &led : crystal)
  {
    led = kNone;
  }
  const int arm = random(6, kMaxRadius + 1);
  const int diagonal = random(2, 5);
  for (int a = 0; a <= arm; a++)
  {
    add(a, 0);
  }
  for (int a = 1; a <= diagonal; a++)
  {
    add(a, a);
  }
  add(diagonal + 1, diagonal);
  const int branchSets[4][2] = {{3, 0}, {4, 0}, {5, 0}, {3, 5}};
  const int set = random(0, 4);
  for (const int a : branchSets[set])
  {
    if (a == 0)
    {
      continue;
    }
    const int length = random(1, 3);
    for (int k = 1; k <= length; k++)
    {
      add(a + k, k);
    }
  }
  twinkleSeed = random(0, 256);
}

void SnowflakePlugin::loop()
{
  if (!timer.isReady(christmas::kFrameMs))
  {
    return;
  }

  Screen.clear();
  const unsigned long now = millis();
  float age = static_cast<float>(now - cycleStart) / 1000.0f;
  if (age >= kCycle)
  {
    cycleStart = now;
    age = 0.0f;
    grow();
  }

  // how far the snowflake reached (in 1/16 LED) and how bright it is
  float radius = 1000.0f;
  float level = 1.0f;
  if (age < kGrow)
  {
    radius = (kMaxRadius + 1) * 16.0f * age / kGrow;
  }
  else if (age >= kGrow + kShine + kFade)
  {
    return;
  }
  else if (age >= kGrow + kShine)
  {
    level = 1.0f - (age - kGrow - kShine) / kFade;
  }

  const float t = static_cast<float>(now - start) / 1000.0f;
  for (int index = 0; index < kSize * kSize; index++)
  {
    const uint8_t distance = crystal[index];
    if (distance == kNone || distance > radius)
    {
      continue;
    }
    const float phase = static_cast<float>((index * 37 + twinkleSeed) % 64) * christmas::kTau / 64.0f;
    const float light = radius - distance < 16.0f
                            ? 255.0f
                            : kShineLow + kShineHigh * christmas::wave(t, kTwinkle, phase);
    plot(index % kSize, index / kSize, light * level);
  }
}

const char *SnowflakePlugin::getName() const
{
  return "Snowflake";
}

bool SnowflakePlugin::isAvailable() const
{
  // only from the first Sunday of Advent to Epiphany
  return christmas::isSeason(christmas::Season::Christmas);
}
