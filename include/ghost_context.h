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

// Outdoor weather, mapped from the Home Assistant weather entity's condition.
enum class WeatherKind
{
  NONE,
  SUNNY,
  CLOUDY,
  RAIN,
  HEAVY_RAIN,
  THUNDER,
  FOG,
  SNOW
};

class GhostContext_
{
public:
  HomeState home = HomeState::UNKNOWN;
  int tempC = 0;
  bool haveTemp = false;
  WeatherKind weather = WeatherKind::NONE;
  bool musicPlaying = false;
  char musicText[64] = {0}; // now-playing "TITLE - ARTIST" for the ticker
  bool busy = false;        // currently in a meeting the user is attending
                            // (calendar on AND dashboard attendance toggle)
  bool meetingSoon = false; // a meeting starts within a few minutes
  long meetingStart = 0;    // epoch of the current meeting's start (0 = none)
  long meetingEnd = 0;      // epoch of the current meeting's end (0 = none)
  uint8_t personality = 1;  // 0 calm, 1 normal, 2 playful, 3 chaotic
  unsigned long lastUpdate = 0;

  // Parse a {"event":"ghost", "home":.., "temp":.., "weather":..,
  // "music":..} message. Any field may be omitted; omitted fields keep
  // their previous value. "unavailable"/unknown home is ignored (hold).
  void updateFromJson(DynamicJsonDocument &doc);
};

extern GhostContext_ GhostContext;
