#pragma once

#include <Arduino.h>
#include <time.h>

/**
 * Non-blocking replacement for getLocalTime()
 *
 * The Arduino cores' getLocalTime() waits up to 5 seconds for SNTP to set the
 * clock, which stalls the caller whenever no time is available (no internet,
 * NTP blocked, right after boot). This uses the same "is the clock set"
 * heuristic (struct tm counts years from 1900, an unsynced clock is in 1970)
 * but returns immediately.
 */
inline bool getSyncedLocalTime(struct tm &timeInfo)
{
  const time_t now = time(nullptr);
  localtime_r(&now, &timeInfo);
  return timeInfo.tm_year > (2016 - 1900);
}

// Whether the clock was set (by NTP), e.g. for clock plugins' isAvailable()
inline bool isTimeSynced()
{
  struct tm timeInfo;
  return getSyncedLocalTime(timeInfo);
}

/**
 * Non-blocking delay helper class
 *
 * Usage:
 *   NonBlockingDelay timer;
 *
 *   void loop() {
 *     if (timer.isReady(1000)) {
 *       // This code runs every 1000ms without blocking
 *     }
 *   }
 */
class NonBlockingDelay
{
private:
  unsigned long previousMillis = 0;
  bool firstRun = true;

public:
  /**
   * Check if the specified interval has elapsed
   * @param interval Time in milliseconds
   * @return true if interval has elapsed, false otherwise
   */
  bool isReady(unsigned long interval)
  {
    unsigned long currentMillis = millis();

    // Allow first run to execute immediately
    if (firstRun)
    {
      previousMillis = currentMillis;
      firstRun = false;
      return true;
    }

    if (currentMillis - previousMillis >= interval)
    {
      previousMillis = currentMillis;
      return true;
    }

    return false;
  }

  /**
   * Reset the timer
   */
  void reset()
  {
    previousMillis = millis();
    firstRun = false;
  }

  /**
   * Force the next isReady() call to return true
   */
  void forceReady()
  {
    firstRun = true;
  }
};
