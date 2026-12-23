#include "messages.h"
#include "timing.h"
#include <SPI.h>

Messages_ &Messages_::getInstance()
{
  static Messages_ instance;
  return instance;
}

void Messages_::add(std::string text,
                    int repeat,
                    int id,
                    int delay,
                    std::vector<int> graph,
                    int miny,
                    int maxy)
{
  // First remove any existing message with same id
  remove(id);

  // Get a message from the pool
  Message *msg = messagePool.acquire();
  if (msg)
  {
    msg->id = id;
    msg->repeat = repeat;
    msg->delay = delay;
    msg->text = text;
    msg->graph = graph;
    msg->miny = miny;
    msg->maxy = maxy;

    activeMessages.push_back(msg);
    previousMinute = -1; // Force immediate display
  }
  else
  {
    Serial.println("Warning: Message pool exhausted!");
  }
}

void Messages_::remove(int id)
{
  // Find and remove message with matching id
  auto it = std::find_if(activeMessages.begin(), activeMessages.end(), [id](const Message *msg) {
    return msg->id == id;
  });

  if (it != activeMessages.end())
  {
    messagePool.release(*it);
    activeMessages.erase(it);
  }
}

void Messages_::scroll()
{
  if (activeMessages.empty())
  {
    return;
  }

  // Release the indicator pixel while the text/graph actually scrolls, so it
  // doesn't stay frozen at its last blink value; the next second tick re-arms it.
  if (indicatorProtected)
  {
    indicatorProtected = false;
    Screen.clearProtectedPixel();
  }

  // pause the active plugin, it would draw into the same buffer meanwhile
  const SYSTEM_STATUS previousStatus = currentStatus;
  currentStatus = LOADING;

  for (auto it = activeMessages.begin(); it != activeMessages.end();)
  {
    Message *msg = *it;

    // Print text and graph for the message
    if (msg->text.length() > 0)
      Screen.scrollText(msg->text.c_str(), msg->delay);
    if (msg->graph.size() > 0)
      Screen.scrollGraph(msg->graph, msg->miny, msg->maxy, msg->delay);

    if (msg->repeat != -1)
    {
      if (--(msg->repeat) < 0)
      {
        messagePool.release(msg);
        it = activeMessages.erase(it);
      }
      else
      {
        ++it;
      }
    }
    else
    {
      ++it;
    }
  }

  currentStatus = previousStatus;
}

void Messages_::scrollMessageEveryMinute()
{
  struct tm timeinfo;

  if (getSyncedLocalTime(timeinfo))
  {
    if (timeinfo.tm_min != previousMinute)
    {
      scroll();
      previousMinute = timeinfo.tm_min;
    }

    if (timeinfo.tm_sec != previousSecond)
    {
      if (!activeMessages.empty())
      {
        uint8_t newIndicatorPixel = timeinfo.tm_sec & 0b00000001;
        if (newIndicatorPixel != indicatorPixel || !indicatorProtected)
        {
          indicatorPixel = newIndicatorPixel;
          indicatorProtected = true;
          Screen.setProtectedPixel(indicatorPixel);
        }
      }
      else if (indicatorProtected)
      {
        indicatorPixel = 0;
        indicatorProtected = false;
        Screen.clearProtectedPixel();
      }
      previousSecond = timeinfo.tm_sec;
    }
  }
}

Messages_ &Messages = Messages.getInstance();