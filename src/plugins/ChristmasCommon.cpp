#include "plugins/ChristmasCommon.h"
#include "screen.h"
#include "timing.h"
#include <math.h>

namespace christmas
{
namespace
{
// the tree in three tiers: first row, then the first and last column of each row
constexpr uint8_t kTreeTop = 3;
constexpr uint8_t kTreeRows = 11;
constexpr uint8_t kTreeLeft[kTreeRows] = {7, 6, 5, 6, 5, 4, 3, 5, 4, 3, 2};
constexpr uint8_t kTreeRight[kTreeRows] = {8, 9, 10, 9, 10, 11, 12, 10, 11, 12, 13};

constexpr uint8_t kBody = 24;
constexpr uint8_t kEdge = 90;
constexpr uint8_t kTrunk = 90;
constexpr uint8_t kPot = 55;
// every few diagonals of the tree a light runs along the garland
constexpr uint8_t kGarlandEvery = 5;
constexpr float kGarlandLow = 50.0f;
constexpr float kGarlandHigh = 200.0f;
constexpr float kGarlandSpeed = 3.0f;
// every 3 s the star sparkles for 0.3 s
constexpr float kSparklePeriod = 3.0f;
constexpr float kSparkleTime = 0.3f;
constexpr float kStarPoint = 150.0f;
constexpr float kStarRay = 120.0f;

constexpr uint8_t kStarCore[][2] = {{7, 1}, {8, 1}};
constexpr uint8_t kStarPoints[][2] = {{7, 0}, {8, 0}, {6, 1}, {9, 1}, {7, 2}, {8, 2}};
constexpr uint8_t kStarRays[][2] = {{5, 0}, {10, 0}, {5, 2}, {10, 2}};

// far flakes fall 0.08 rows per frame at 90, near ones 0.3 at 255
constexpr float kFlakeSlow = 0.08f;
constexpr float kFlakeFast = 0.3f;
constexpr float kFlakeDim = 90.0f;
constexpr float kFlakeBright = 255.0f;
constexpr float kSwaySpeed = 1.3f;
} // namespace

void plot(int x, int y, float value)
{
  if (x < 0 || y < 0 || x >= kSize || y >= kSize)
  {
    return;
  }
  const int brightness = constrain(static_cast<int>(value + 0.5f), 0, 255);
  if (brightness > Screen.getBufferIndex(y * kSize + x))
  {
    Screen.setPixel(x, y, 1, brightness);
  }
}

float randomFloat(float low, float high)
{
  return low + (high - low) * static_cast<float>(random(0, 10001)) / 10000.0f;
}

float wave(float t, float speed, float phase)
{
  return 0.5f + 0.5f * sinf(phase + t * speed);
}

void newFlake(Flake &flake, bool anywhere, float dim)
{
  const float depth = randomFloat(0.0f, 1.0f);
  flake.x = randomFloat(0.0f, kSize);
  flake.y = anywhere ? randomFloat(-kSize, kSize) : randomFloat(-3.0f, -0.5f);
  flake.speed = kFlakeSlow + (kFlakeFast - kFlakeSlow) * depth;
  flake.brightness = static_cast<uint8_t>(dim * (kFlakeDim + (kFlakeBright - kFlakeDim) * depth));
  flake.phase = randomFloat(0.0f, kTau);
  flake.sway = randomFloat(0.2f, 0.7f);
}

int flakeColumn(const Flake &flake, float t)
{
  const int column =
      static_cast<int>(floorf(flake.x + flake.sway * sinf(flake.phase + t * kSwaySpeed)));
  return ((column % kSize) + kSize) % kSize;
}

void LightSnow::setup(uint8_t flakeCount, float flakeDim)
{
  // no min(): it would take the static member by reference (no definition before C++17)
  count = flakeCount;
  if (count > kMaxFlakes)
  {
    count = kMaxFlakes;
  }
  dim = flakeDim;
  for (uint8_t i = 0; i < count; i++)
  {
    newFlake(flakes[i], true, dim);
  }
}

void LightSnow::draw(float t)
{
  for (uint8_t i = 0; i < count; i++)
  {
    Flake &flake = flakes[i];
    flake.y += flake.speed;
    if (flake.y >= kSize)
    {
      newFlake(flake, false, dim);
      continue;
    }
    const int x = flakeColumn(flake, t);
    const int y = static_cast<int>(floorf(flake.y));
    if (y >= 0 && Screen.getBufferIndex(y * kSize + x) == 0)
    {
      plot(x, y, flake.brightness);
    }
  }
}

void TreeArt::setup()
{
  // the baubles: random places inside the tree, never two on the same LED
  for (uint8_t i = 0; i < kOrnaments; i++)
  {
    bool taken = true;
    while (taken)
    {
      const uint8_t row = random(0, kTreeRows);
      if (kTreeRight[row] - kTreeLeft[row] < 2)
      {
        continue;
      }
      ornamentY[i] = kTreeTop + row;
      ornamentX[i] = random(kTreeLeft[row] + 1, kTreeRight[row]);
      taken = false;
      for (uint8_t j = 0; j < i; j++)
      {
        taken = taken || (ornamentX[j] == ornamentX[i] && ornamentY[j] == ornamentY[i]);
      }
    }
    ornamentPhase[i] = randomFloat(0.0f, kTau);
    ornamentSpeed[i] = randomFloat(1.5f, 4.0f);
  }
  snow.setup(6, 0.2f);
}

void TreeArt::draw(float t)
{
  for (uint8_t row = 0; row < kTreeRows; row++)
  {
    const uint8_t y = kTreeTop + row;
    for (uint8_t x = kTreeLeft[row]; x <= kTreeRight[row]; x++)
    {
      const bool edge = x == kTreeLeft[row] || x == kTreeRight[row];
      plot(x, y, edge ? kEdge : kBody);
      if (!edge && (x + y) % kGarlandEvery == 0)
      {
        plot(x, y, kGarlandLow + kGarlandHigh * wave(t, -kGarlandSpeed, x * 0.8f));
      }
    }
  }
  for (uint8_t i = 0; i < kOrnaments; i++)
  {
    const float light = wave(t, ornamentSpeed[i], ornamentPhase[i]);
    plot(ornamentX[i], ornamentY[i], 255.0f * light * light * light);
  }
  drawStar(t);
  plot(7, 14, kTrunk);
  plot(8, 14, kTrunk);
  for (uint8_t x = 6; x <= 9; x++)
  {
    plot(x, 15, kPot);
  }
  snow.draw(t);
}

void TreeArt::drawStar(float t)
{
  const float pulse = 0.8f + 0.2f * sinf(t * 2.0f);
  const bool sparkle = fmodf(t, kSparklePeriod) < kSparkleTime;
  for (const auto &point : kStarCore)
  {
    plot(point[0], point[1], sparkle ? 255.0f : 255.0f * pulse);
  }
  for (const auto &point : kStarPoints)
  {
    plot(point[0], point[1], sparkle ? 255.0f : kStarPoint * pulse);
  }
  if (sparkle)
  {
    for (const auto &point : kStarRays)
    {
      plot(point[0], point[1], kStarRay);
    }
  }
}

bool isSeason(Season season)
{
  struct tm now;
  if (!getSyncedLocalTime(now))
  {
    return true;
  }

  // January 1 to 6
  if (now.tm_mon == 0)
  {
    return season == Season::Christmas && now.tm_mday <= 6;
  }

  // the first Sunday of Advent is four Sundays before Christmas Day, the
  // fourth Sunday of Advent is the last Sunday before it
  struct tm christmasDay = {};
  christmasDay.tm_year = now.tm_year;
  christmasDay.tm_mon = 11;
  christmasDay.tm_mday = 25;
  christmasDay.tm_hour = 12;
  mktime(&christmasDay);
  const int fourthAdvent =
      christmasDay.tm_yday - (christmasDay.tm_wday == 0 ? 7 : christmasDay.tm_wday);
  const int firstAdvent = fourthAdvent - 21;

  if (now.tm_yday < firstAdvent)
  {
    return false;
  }
  return season == Season::Christmas || now.tm_yday <= christmasDay.tm_yday;
}
} // namespace christmas
