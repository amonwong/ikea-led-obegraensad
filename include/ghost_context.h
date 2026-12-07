#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

// Household context pushed from Home Assistant over the websocket as a
// {"event":"ghost", ...} message. Stored globally so it survives whichever
// plugin is active; the Smart Ghost mode reads it when it renders.
enum class HomeState
{
  UNKNOWN,
  HOME,   // armed_home / disarmed: someone home and awake
  AWAY,   // armed_away: nobody home
  ASLEEP  // armed_night: household night mode
};

class GhostContext_
{
public:
  HomeState home = HomeState::UNKNOWN;
  int tempC = 0;
  bool haveTemp = false;
  int weatherCode = -1;
  bool musicPlaying = false;
  unsigned long lastUpdate = 0;

  // Parse a {"event":"ghost", "home":.., "temp":.., "weather":..,
  // "music":..} message. Any field may be omitted; omitted fields keep
  // their previous value. "unavailable"/unknown home is ignored (hold).
  void updateFromJson(DynamicJsonDocument &doc);
};

extern GhostContext_ GhostContext;
