// ColaControl brain - Cola Forests - MIT license
// All the rules live here, away from the hardware, so they can be tested on any computer.
// See tests/test_brain.cpp. Times are milliseconds and survive the 49 day clock rollover.
#pragma once
#include <cmath>
#include <cstdint>

namespace cola {

enum class Status : uint8_t { STEADY, VENTING, MISTING, SENSOR_LOST, WATER_ON_FLOOR, CHECK_SETTINGS, MIST_NOT_WORKING, TOO_HOT };

inline const char *text(Status s) {
  switch (s) {
    case Status::VENTING: return "VENTING";
    case Status::MISTING: return "MISTING";
    case Status::SENSOR_LOST: return "SENSOR LOST";
    case Status::WATER_ON_FLOOR: return "WATER ON FLOOR";
    case Status::CHECK_SETTINGS: return "CHECK SETTINGS";
    case Status::MIST_NOT_WORKING: return "MIST NOT WORKING";
    case Status::TOO_HOT: return "TOO HOT";
    default: return "STEADY";
  }
}
inline bool is_alarm(Status s) { return s >= Status::SENSOR_LOST; }

struct Settings { float max_temp = 28, max_rh = 65, min_rh = 45; };   // Celsius and percent

// Saturation vapor pressure in kPa (Tetens), and leaf VPD.
inline float svp(float t) { return 0.6108f * std::exp(17.27f * t / (t + 237.3f)); }
inline float vpd(float air, float rh, float leaf) {
  if (std::isnan(air) || std::isnan(rh)) return NAN;
  if (std::isnan(leaf)) leaf = air;
  return svp(leaf) - svp(air) * rh / 100.0f;
}

class Brain {
 public:
  static constexpr uint32_t MIN = 60000;
  static constexpr uint32_t FAN_MIN_ON = 2 * MIN;     // no rapid clicking
  static constexpr uint32_t MIST_MIN_OFF = 3 * MIN;
  static constexpr uint32_t MIST_MAX_ON = 15 * MIN;   // still dry after this: empty tank, or something is wrong
  static constexpr uint32_t MIST_REST = 30 * MIN;
  static constexpr uint32_t FLOOR_DRY = 10 * MIN;     // floor must stay dry this long
  static constexpr uint32_t HOT_FOR = 10 * MIN;

  bool fan = false, mist = false;
  Status status = Status::STEADY;

  void step(uint32_t now, float t, float rh, bool leak, const Settings &s) {
    if (leak) { wet_ = true; wet_at_ = now; }
    else if (wet_ && now - wet_at_ >= FLOOR_DRY) wet_ = false;
    if (resting_ && now - rest_at_ >= MIST_REST) resting_ = false;

    const bool lost = std::isnan(t) || std::isnan(rh) || t < -20 || t > 70 || rh < 1 || rh > 100;
    if (lost) {                       // blind: vent, and never add water
      set_fan(true, now, true); set_mist(false, now); hot_ = false;
      status = Status::SENSOR_LOST; return;
    }
    const bool bad = !(s.min_rh + 8 <= s.max_rh);   // limits too close: fan and mist would fight

    if (t > s.max_temp || rh > s.max_rh) set_fan(true, now, true);
    else if (t < s.max_temp - 1 && rh < s.max_rh - 4) set_fan(false, now, false);

    bool want = mist;
    if (rh < s.min_rh) want = true;
    else if (rh > s.min_rh + 4) want = false;
    if (mist && now - mist_at_ >= MIST_MAX_ON) { resting_ = true; rest_at_ = now; }
    if (fan || wet_ || bad || resting_) want = false;
    if (want && !mist && mist_ran_ && now - mist_at_ < MIST_MIN_OFF) want = false;
    set_mist(want, now);

    if (t > s.max_temp + 5) { if (!hot_) { hot_ = true; hot_at_ = now; } } else hot_ = false;

    status = wet_ ? Status::WATER_ON_FLOOR
           : hot_ && now - hot_at_ >= HOT_FOR ? Status::TOO_HOT
           : bad ? Status::CHECK_SETTINGS
           : resting_ ? Status::MIST_NOT_WORKING
           : fan ? Status::VENTING : mist ? Status::MISTING : Status::STEADY;
  }

 private:
  void set_fan(bool on, uint32_t now, bool force) {
    if (on == fan || (!force && now - fan_at_ < FAN_MIN_ON)) return;
    fan = on; fan_at_ = now;
  }
  void set_mist(bool on, uint32_t now) {
    if (on == mist) return;
    mist = on; mist_at_ = now; if (on) mist_ran_ = true;
  }
  uint32_t fan_at_ = 0, mist_at_ = 0, wet_at_ = 0, rest_at_ = 0, hot_at_ = 0;
  bool wet_ = false, resting_ = false, hot_ = false, mist_ran_ = false;
};

// The one brain the firmware uses.
inline Brain &brain() { static Brain b; return b; }

}  // namespace cola
