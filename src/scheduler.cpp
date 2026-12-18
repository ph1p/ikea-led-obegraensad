#include "scheduler.h"
#include "websocket.h"

#ifdef ESP32
#define LOCK_SCHEDULE() std::lock_guard<std::recursive_mutex> scheduleLock(scheduleMutex)
#else
#define LOCK_SCHEDULE()
#endif

PluginScheduler &PluginScheduler::getInstance()
{
  static PluginScheduler instance;
  return instance;
}

std::vector<ScheduleItem> PluginScheduler::getSchedule() const
{
  LOCK_SCHEDULE();
  return schedule;
}

bool PluginScheduler::hasSchedule() const
{
  LOCK_SCHEDULE();
  return !schedule.empty();
}

void PluginScheduler::addItem(int pluginId, unsigned long durationSeconds)
{
  LOCK_SCHEDULE();
  ScheduleItem item = {
      .pluginId = pluginId,
      .duration = durationSeconds * 1000 // Convert to milliseconds
  };
  schedule.push_back(item);
}

void PluginScheduler::clearSchedule(bool emptyStorage)
{
  LOCK_SCHEDULE();
  currentIndex = 0;
  isActive = false;
  waitingForAvailable = false;
#ifdef ENABLE_STORAGE
  if (emptyStorage)
  {
    schedule.clear();
    storage.begin("led-wall");
    storage.putString("schedule", "");
    storage.putInt("scheduleactive", 0);
    storage.end();
  }
#else
  if (emptyStorage)
  {
    schedule.clear();
  }
#endif
}

void PluginScheduler::start()
{
  LOCK_SCHEDULE();
  if (!schedule.empty())
  {
    currentIndex = 0;
    lastSwitch = millis();
    isActive = true;
    requestPersist();
    switchToCurrentPlugin();
  }
}

void PluginScheduler::stop()
{
  isActive = false;
  requestPersist();
}

void PluginScheduler::requestPersist()
{
  needsPersist = true;
  lastPersistRequest = millis();
}

void PluginScheduler::checkAndPersist()
{
#ifdef ENABLE_STORAGE
  if (needsPersist && (millis() - lastPersistRequest >= PERSIST_DELAY_MS))
  {
    storage.begin("led-wall", false);
    storage.putInt("scheduleactive", isActive ? 1 : 0);
    storage.end();
    needsPersist = false;
  }
#else
  needsPersist = false;
#endif
}

void PluginScheduler::update()
{
  checkAndPersist();

  LOCK_SCHEDULE();
  if (!isActive || schedule.empty())
    return;

  unsigned long currentTime = millis();

  // nothing was available: switch as soon as an entry is
  if (waitingForAvailable)
  {
    lastSwitch = currentTime;
    switchToCurrentPlugin();
    return;
  }

  // move on early when the current plugin has nothing to show anymore
  Plugin *current = pluginManager.getPluginById(schedule[currentIndex].pluginId);
  bool currentAvailable = current && current->isAvailable();

  if (!currentAvailable || currentTime - lastSwitch >= schedule[currentIndex].duration)
  {
    currentIndex = (currentIndex + 1) % schedule.size();
    lastSwitch = currentTime;
    switchToCurrentPlugin();
  }
}

void PluginScheduler::switchToCurrentPlugin()
{
  LOCK_SCHEDULE();
  if (schedule.empty())
    return;

  // starting at currentIndex, switch to the first plugin that is available
  for (size_t checked = 0; checked < schedule.size(); checked++)
  {
    Plugin *plugin = pluginManager.getPluginById(schedule[currentIndex].pluginId);
    if (plugin && plugin->isAvailable())
    {
      waitingForAvailable = false;
      pluginManager.setActivePluginById(schedule[currentIndex].pluginId);
#ifdef ENABLE_SERVER
      sendInfo();
#endif
      return;
    }
    currentIndex = (currentIndex + 1) % schedule.size();
  }
  // none is available: keep showing the current plugin, try again next update()
  waitingForAvailable = true;
}

void PluginScheduler::init()
{
#ifdef ENABLE_STORAGE
  storage.begin("led-wall", true);
  int storedActive = storage.getInt("scheduleactive", 0);
  bool scheduleIsSet = setScheduleByJSONString(getStoredString(storage, "schedule"));

  isActive = (storedActive == 1);
  storage.end();

  LOCK_SCHEDULE();
  if (isActive && !schedule.empty())
  {
    currentIndex = 0;
    lastSwitch = millis();
    switchToCurrentPlugin();
  }
#endif
}

bool PluginScheduler::setScheduleByJSONString(String scheduleJson)
{
  if (scheduleJson.length() == 0)
  {
    return false;
  }

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, scheduleJson);

  if (error)
  {
    return false;
  }

  LOCK_SCHEDULE();
  clearSchedule(true);

#ifdef ENABLE_STORAGE
  storage.begin("led-wall");
  storage.putString("schedule", scheduleJson);
  storage.end();
#endif

  clearSchedule();

  for (const auto &item : doc.as<JsonArray>())
  {
    if (item["pluginId"].is<int>() && item["duration"].is<unsigned long>())
    {
      int pluginId = item["pluginId"].as<int>();
      unsigned long duration = item["duration"].as<unsigned long>();
      addItem(pluginId, duration);
    }
  }
  return true;
}

PluginScheduler &Scheduler = PluginScheduler::getInstance();
