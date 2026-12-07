#include "ghost_context.h"
#include <string.h>

GhostContext_ GhostContext;

void GhostContext_::updateFromJson(DynamicJsonDocument &doc)
{
  const char *h = doc["home"];
  if (h)
  {
    if (!strcmp(h, "armed_home") || !strcmp(h, "disarmed") || !strcmp(h, "home"))
    {
      home = HomeState::HOME;
    }
    else if (!strcmp(h, "armed_away") || !strcmp(h, "away"))
    {
      home = HomeState::AWAY;
    }
    else if (!strcmp(h, "armed_night") || !strcmp(h, "asleep") || !strcmp(h, "night"))
    {
      home = HomeState::ASLEEP;
    }
    // "unavailable" or anything else: hold the previous state
  }

  if (doc["temp"].is<int>())
  {
    tempC = doc["temp"].as<int>();
    haveTemp = true;
  }
  if (doc["weather"].is<int>())
  {
    weatherCode = doc["weather"].as<int>();
  }
  if (doc["music"].is<bool>())
  {
    musicPlaying = doc["music"].as<bool>();
  }

  lastUpdate = millis();
}
