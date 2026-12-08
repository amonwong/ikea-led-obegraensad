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

  // Weather is the Home Assistant condition string (sunny, rainy, pouring,
  // lightning, cloudy, fog, snowy, ...). Map it to a coarse kind.
  const char *w = doc["weather"];
  if (w)
  {
    if (!strcmp(w, "sunny") || !strcmp(w, "clear-night"))
      weather = WeatherKind::SUNNY;
    else if (!strcmp(w, "pouring"))
      weather = WeatherKind::HEAVY_RAIN;
    else if (!strcmp(w, "rainy") || !strcmp(w, "snowy-rainy") || !strcmp(w, "hail"))
      weather = WeatherKind::RAIN;
    else if (!strcmp(w, "lightning") || !strcmp(w, "lightning-rainy"))
      weather = WeatherKind::THUNDER;
    else if (!strcmp(w, "fog"))
      weather = WeatherKind::FOG;
    else if (!strcmp(w, "snowy"))
      weather = WeatherKind::SNOW;
    else // cloudy, partlycloudy, windy, exceptional, ...
      weather = WeatherKind::CLOUDY;
  }

  if (doc["music"].is<bool>())
  {
    musicPlaying = doc["music"].as<bool>();
  }
  const char *mt = doc["music_text"];
  if (mt)
  {
    strncpy(musicText, mt, sizeof(musicText) - 1);
    musicText[sizeof(musicText) - 1] = '\0';
  }
  if (doc["busy"].is<bool>())
  {
    busy = doc["busy"].as<bool>();
  }
  if (doc["meeting_soon"].is<bool>())
  {
    meetingSoon = doc["meeting_soon"].as<bool>();
  }
  if (doc["meeting_start"].is<long>())
  {
    meetingStart = doc["meeting_start"].as<long>();
  }
  if (doc["meeting_end"].is<long>())
  {
    meetingEnd = doc["meeting_end"].as<long>();
  }
  if (doc["pers"].is<int>())
  {
    int p = doc["pers"].as<int>();
    if (p >= 0 && p <= 3)
    {
      personality = (uint8_t)p;
    }
  }

  lastUpdate = millis();
}
