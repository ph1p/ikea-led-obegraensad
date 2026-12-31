#include "plugins/NewYearPlugin.h"

void NewYearPlugin::resetState()
{
  mode = Mode::WaitingForTime;
  timeinfo = {};
  frameCounter = 0;
  celebrationStartMs = 0;
  lastBurstMs = 0;
  lastScrollMs = 0;
  lastPhase = 0;
  scrollOffset = -COLS;
  memset(particles, 0, sizeof(particles));
  frameTimer.forceReady();
}

bool NewYearPlugin::nextNewYearEpoch(const struct tm &localTime, time_t &targetSeconds) const
{
  struct tm target = {};
  target.tm_year = localTime.tm_year + 1;
  target.tm_mon = 0;
  target.tm_mday = 1;
  target.tm_hour = 0;
  target.tm_min = 0;
  target.tm_sec = 0;
  target.tm_isdst = -1;

  targetSeconds = mktime(&target);
  return targetSeconds >= 0;
}

void NewYearPlugin::updateModeAndTime(long &secondsRemaining)
{
  secondsRemaining = 0;

  if (!getSyncedLocalTime(timeinfo))
  {
    mode = Mode::WaitingForTime;
    return;
  }

  if (timeinfo.tm_mon == 0 && timeinfo.tm_mday == 1)
  {
    if (mode != Mode::Celebrate)
    {
      mode = Mode::Celebrate;
      celebrationStartMs = millis();
      lastBurstMs = celebrationStartMs - BURST_INTERVAL_MS;
      lastScrollMs = celebrationStartMs;
      lastPhase = 0;
      scrollOffset = -COLS;
      memset(particles, 0, sizeof(particles));
    }
    return;
  }

  const time_t nowSeconds = mktime(&timeinfo);
  time_t targetSeconds;
  if (nowSeconds < 0 || !nextNewYearEpoch(timeinfo, targetSeconds))
  {
    mode = Mode::WaitingForTime;
    return;
  }

  const double diff = difftime(targetSeconds, nowSeconds);
  if (diff <= 0)
  {
    mode = Mode::WaitingForTime;
    return;
  }

  secondsRemaining = (long)diff;
  mode = Mode::Countdown;
}

void NewYearPlugin::renderWaiting()
{
  Screen.clear();
  const unsigned long now = millis();
  const int position = (int)((now / 90) % COLS);
  Screen.setPixel(position, 0, 1, 180);
  Screen.setPixel(COLS - 1 - position, ROWS - 1, 1, 180);

  const uint8_t pulse = (now / PULSE_SLOW_MS) % 2 == 0 ? 220 : 40;
  Screen.setPixel(7, 7, 1, pulse);
  Screen.setPixel(8, 7, 1, pulse);
  Screen.setPixel(7, 8, 1, pulse);
  Screen.setPixel(8, 8, 1, pulse);
}

void NewYearPlugin::renderCountdown(long secondsRemaining)
{
  Screen.clear();
  const long days = secondsRemaining / 86400;
  const long hours = (secondsRemaining % 86400) / 3600;
  const long minutes = (secondsRemaining % 3600) / 60;
  const long seconds = secondsRemaining % 60;

  if (days > 0)
  {
    if (days >= 100)
    {
      Screen.drawBitmap(1, 1, smallNumbers[days / 100], sizeof(smallNumbers[0]), 4, MAX_BRIGHTNESS);
      Screen.drawBitmap(
          6, 1, smallNumbers[(days / 10) % 10], sizeof(smallNumbers[0]), 4, MAX_BRIGHTNESS);
      Screen.drawBitmap(11, 1, smallNumbers[days % 10], sizeof(smallNumbers[0]), 4, MAX_BRIGHTNESS);
    }
    else
    {
      Screen.drawBitmap(0, 0, bigNumbers[days / 10], sizeof(bigNumbers[0]), 8, MAX_BRIGHTNESS);
      Screen.drawBitmap(8, 0, bigNumbers[days % 10], sizeof(bigNumbers[0]), 8, MAX_BRIGHTNESS);
    }

    Screen.drawBitmap(0, 9, bigNumbers[hours / 10], sizeof(bigNumbers[0]), 8, MAX_BRIGHTNESS);
    Screen.drawBitmap(8, 9, bigNumbers[hours % 10], sizeof(bigNumbers[0]), 8, MAX_BRIGHTNESS);

    Screen.setPixel(0, 7, 1, 160);
    Screen.setPixel(1, 7, 1, 160);
    Screen.setPixel(13, 8, 1, 160);
    Screen.setPixel(14, 8, 1, 160);
    Screen.setPixel(15, 8, 1, 160);
    return;
  }

  if (secondsRemaining >= 60)
  {
    Screen.drawBitmap(0, 0, bigNumbers[hours / 10], sizeof(bigNumbers[0]), 8, MAX_BRIGHTNESS);
    Screen.drawBitmap(8, 0, bigNumbers[hours % 10], sizeof(bigNumbers[0]), 8, MAX_BRIGHTNESS);
    Screen.drawBitmap(0, 9, bigNumbers[minutes / 10], sizeof(bigNumbers[0]), 8, MAX_BRIGHTNESS);
    Screen.drawBitmap(8, 9, bigNumbers[minutes % 10], sizeof(bigNumbers[0]), 8, MAX_BRIGHTNESS);

    const uint8_t colon = (millis() / PULSE_SLOW_MS) % 2 == 0 ? MAX_BRIGHTNESS : 0;
    Screen.setPixel(7, 7, 1, colon);
    Screen.setPixel(8, 8, 1, colon);
    return;
  }

  const bool pulse = (millis() / (secondsRemaining < 10 ? PULSE_FAST_MS : PULSE_SLOW_MS)) % 2 == 0;
  const uint8_t digitBrightness = pulse ? MAX_BRIGHTNESS : 180;
  Screen.drawBitmap(0, 4, bigNumbers[seconds / 10], sizeof(bigNumbers[0]), 8, digitBrightness);
  Screen.drawBitmap(8, 4, bigNumbers[seconds % 10], sizeof(bigNumbers[0]), 8, digitBrightness);

  const uint8_t frameBrightness = pulse ? 200 : 60;
  if (secondsRemaining < 10)
  {
    for (int x = 0; x < COLS; x++)
    {
      Screen.setPixel(x, 0, 1, frameBrightness);
      Screen.setPixel(x, ROWS - 1, 1, frameBrightness);
    }
  }
  else
  {
    Screen.setPixel(0, 0, 1, frameBrightness);
    Screen.setPixel(COLS - 1, 0, 1, frameBrightness);
    Screen.setPixel(0, ROWS - 1, 1, frameBrightness);
    Screen.setPixel(COLS - 1, ROWS - 1, 1, frameBrightness);
  }
}

void NewYearPlugin::spawnBurst(int centerX, int centerY)
{
  static const int8_t dirX[16] = {1, 1, 0, -1, -1, -1, 0, 1, 2, 1, 0, -1, -2, -1, 0, 1};
  static const int8_t dirY[16] = {0, 1, 1, 1, 0, -1, -1, -1, 0, 2, 2, 2, 0, -2, -2, -2};

  int spawned = 0;
  for (int i = 0; i < MAX_PARTICLES && spawned < PARTICLES_PER_BURST; i++)
  {
    if (particles[i].life != 0)
    {
      continue;
    }

    const int direction = random(0, 16);
    const uint8_t speed = random(0, 4) == 0 ? 2 : 1;
    particles[i].x = (int8_t)centerX;
    particles[i].y = (int8_t)centerY;
    particles[i].vx = (int8_t)(dirX[direction] * speed);
    particles[i].vy = (int8_t)(dirY[direction] * speed);
    particles[i].maxLife = (uint8_t)random(7, 13);
    particles[i].life = particles[i].maxLife;
    particles[i].brightness = (uint8_t)random(160, 256);
    spawned++;
  }
}

void NewYearPlugin::updateParticles()
{
  for (int i = 0; i < MAX_PARTICLES; i++)
  {
    Particle &particle = particles[i];
    if (particle.life == 0)
    {
      continue;
    }

    particle.x = (int8_t)(particle.x + particle.vx);
    particle.y = (int8_t)(particle.y + particle.vy);
    if ((frameCounter % 3) == 0 && particle.vy < 3)
    {
      particle.vy++;
    }
    particle.life--;
  }
}

void NewYearPlugin::drawParticles()
{
  for (int i = 0; i < MAX_PARTICLES; i++)
  {
    const Particle &particle = particles[i];
    if (particle.life == 0 || particle.x < 0 || particle.x >= COLS || particle.y < 0 ||
        particle.y >= ROWS)
    {
      continue;
    }

    const uint8_t brightness =
        (uint8_t)((uint16_t)particle.brightness * particle.life / particle.maxLife);
    if (brightness >= MIN_EDGE_BRIGHTNESS)
    {
      Screen.setPixel((uint8_t)particle.x, (uint8_t)particle.y, 1, brightness);
    }
  }
}

void NewYearPlugin::drawGreeting(unsigned long now)
{
  static const char GREETING[] = "HAPPY NEW YEAR ";
  const int greetingLength = sizeof(GREETING) - 1;
  const font &currentFont = fonts[0];
  const int textWidth = greetingLength * (currentFont.sizeX + 1);

  if (now - lastScrollMs >= SCROLL_STEP_MS)
  {
    lastScrollMs = now;
    scrollOffset++;
    if (scrollOffset > textWidth)
    {
      scrollOffset = -COLS;
    }
  }

  for (int i = 0; i < greetingLength; i++)
  {
    const int xPos = i * (currentFont.sizeX + 1) - scrollOffset;
    if (xPos > -8 && xPos < COLS)
    {
      const uint8_t glyphIndex = (uint8_t)GREETING[i] - currentFont.offset;
      Screen.drawBitmap(
          xPos, 4, fontGlyph(currentFont, glyphIndex), currentFont.sizeY, 8, MAX_BRIGHTNESS);
    }
  }
}

void NewYearPlugin::renderCelebration()
{
  const unsigned long now = millis();
  const unsigned long phase = (now - celebrationStartMs) / GREETING_PHASE_MS;
  if (phase != lastPhase)
  {
    lastPhase = phase;
    scrollOffset = -COLS;
    lastScrollMs = now;
  }

  if (now - lastBurstMs >= BURST_INTERVAL_MS)
  {
    lastBurstMs = now;
    spawnBurst(random(3, 13), random(3, 13));
  }

  updateParticles();
  Screen.clear();
  drawParticles();

  if (phase % 2 == 1)
  {
    drawGreeting(now);
  }
}

void NewYearPlugin::setup()
{
  resetState();
  Screen.clear();
}

void NewYearPlugin::loop()
{
  if (!frameTimer.isReady(FRAME_INTERVAL_MS))
  {
    return;
  }

  frameCounter++;

  long secondsRemaining = 0;
  updateModeAndTime(secondsRemaining);

  switch (mode)
  {
  case Mode::WaitingForTime:
    renderWaiting();
    break;
  case Mode::Countdown:
    renderCountdown(secondsRemaining);
    break;
  case Mode::Celebrate:
    renderCelebration();
    break;
  }
}

void NewYearPlugin::teardown()
{
  Screen.clear();
}

const char *NewYearPlugin::getName() const
{
  return "New Year";
}
