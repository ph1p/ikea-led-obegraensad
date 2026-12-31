#pragma once

#include "PluginManager.h"
#include "timing.h"

class NewYearPlugin : public Plugin
{
private:
  enum class Mode
  {
    WaitingForTime,
    Countdown,
    Celebrate
  };

  struct Particle
  {
    int8_t x;
    int8_t y;
    int8_t vx;
    int8_t vy;
    uint8_t life;
    uint8_t maxLife;
    uint8_t brightness;
  };

  static constexpr unsigned long FRAME_INTERVAL_MS = 50;
  static constexpr unsigned long BURST_INTERVAL_MS = 450;
  static constexpr unsigned long SCROLL_STEP_MS = 90;
  static constexpr unsigned long GREETING_PHASE_MS = 8000;
  static constexpr unsigned long PULSE_SLOW_MS = 500;
  static constexpr unsigned long PULSE_FAST_MS = 250;
  static constexpr int MAX_PARTICLES = 48;
  static constexpr int PARTICLES_PER_BURST = 12;

  Mode mode = Mode::WaitingForTime;
  struct tm timeinfo = {};
  unsigned long frameCounter = 0;
  unsigned long celebrationStartMs = 0;
  unsigned long lastBurstMs = 0;
  unsigned long lastScrollMs = 0;
  unsigned long lastPhase = 0;
  int scrollOffset = -COLS;
  NonBlockingDelay frameTimer;
  Particle particles[MAX_PARTICLES] = {};

  void resetState();
  void updateModeAndTime(long &secondsRemaining);
  bool nextNewYearEpoch(const struct tm &localTime, time_t &targetSeconds) const;
  void renderWaiting();
  void renderCountdown(long secondsRemaining);
  void renderCelebration();
  void spawnBurst(int centerX, int centerY);
  void updateParticles();
  void drawParticles();
  void drawGreeting(unsigned long now);

public:
  void setup() override;
  void loop() override;
  void teardown() override;
  const char *getName() const override;
};
