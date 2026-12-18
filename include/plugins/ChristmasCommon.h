#pragma once

#include <Arduino.h>

// Shared by the Christmas plugins (Christmas Tree, Snowfall, Snowflake, Advent Candles,
// Christmas Countdown): drawing helpers, light snow and the tree. Made for the warm white
// LEDs of the lamp: shapes and brightness, no colors.
namespace christmas
{
constexpr uint8_t kSize = 16;
// 12.5 frames per second
constexpr unsigned long kFrameMs = 80;
constexpr float kTau = 6.2831853f;

enum class Season
{
  // from the first Sunday of Advent to Christmas Day (December 25)
  Advent,
  // from the first Sunday of Advent to Epiphany (January 6)
  Christmas,
};

// Whether today is in the season, for the plugins' isAvailable(). Without a
// synced clock the date is unknown: true then, so no plugin disappears.
bool isSeason(Season season);

// lights a LED, the brighter value wins; outside the matrix: nothing
void plot(int x, int y, float value);
float randomFloat(float low, float high);
// a smooth 0..1 oscillation
float wave(float t, float speed, float phase = 0.0f);

struct Flake
{
  float x;
  float y;
  float speed;
  float phase;
  float sway;
  uint8_t brightness;
};

// a flake above the matrix (anywhere: at any height, for the start); near flakes are
// faster and brighter than far ones, dim makes all of them dimmer
void newFlake(Flake &flake, bool anywhere, float dim = 1.0f);
// the column of a flake at second t, swaying around its own
int flakeColumn(const Flake &flake, float t);

// a few dim flakes falling behind a picture: drawn only on the LEDs that are off
class LightSnow
{
private:
  static constexpr uint8_t kMaxFlakes = 8;
  Flake flakes[kMaxFlakes];
  uint8_t count = 0;
  float dim = 1.0f;

public:
  void setup(uint8_t flakeCount, float flakeDim);
  void draw(float t);
};

// the tree: a pulsing star that sparkles, a garland of running lights, twinkling baubles
class TreeArt
{
private:
  static constexpr uint8_t kOrnaments = 9;
  uint8_t ornamentX[kOrnaments];
  uint8_t ornamentY[kOrnaments];
  float ornamentPhase[kOrnaments];
  float ornamentSpeed[kOrnaments];
  LightSnow snow;

  void drawStar(float t);

public:
  void setup();
  void draw(float t);
};
} // namespace christmas
