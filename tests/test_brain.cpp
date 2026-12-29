// Run:  c++ -std=c++17 -Wall -Wextra -I. tests/test_brain.cpp -o /tmp/t && /tmp/t
#include "cola_brain.h"
#include <cstdio>
#include <initializer_list>
using namespace cola;
static int bad = 0, n = 0;
#define OK(c) do { n++; if (!(c)) { bad++; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
constexpr uint32_t M = 60000;

int main() {
  Settings s;
  { Brain b; b.step(0, 24, 55, false, s); OK(!b.fan && !b.mist && b.status == Status::STEADY); }
  { Brain b; b.step(0, 29, 55, false, s); OK(b.fan && b.status == Status::VENTING);
    b.step(3 * M, 27.5, 55, false, s); OK(b.fan);                    // not settled yet
    b.step(4 * M, 26.5, 55, false, s); OK(!b.fan); }
  { Brain b; b.step(0, 24, 70, false, s); OK(b.fan); b.step(1 * M, 24, 50, false, s); OK(b.fan);   // minimum run
    b.step(2 * M, 24, 50, false, s); OK(!b.fan); }
  { Brain b; b.step(0, 24, 40, false, s); OK(b.mist && b.status == Status::MISTING);
    b.step(M, 24, 47, false, s); OK(b.mist); b.step(2 * M, 24, 50, false, s); OK(!b.mist);
    b.step(3 * M, 24, 40, false, s); OK(!b.mist); b.step(5 * M, 24, 40, false, s); OK(b.mist); }  // rest between runs
  { Brain b; b.step(0, 30, 40, false, s); OK(b.fan && !b.mist); }    // never both
  { Brain b; b.step(0, 24, 40, false, s); b.step(M, 24, 40, true, s); OK(!b.mist && b.status == Status::WATER_ON_FLOOR);
    b.step(5 * M, 24, 40, false, s); OK(!b.mist); b.step(11 * M, 24, 40, false, s); OK(b.mist); }
  for (float t : {NAN, -45.0f, 130.0f}) { Brain b; b.step(0, 24, 40, false, s); OK(b.mist);
    b.step(M, t, 40, false, s); OK(b.fan && !b.mist && b.status == Status::SENSOR_LOST); }
  { Brain b; b.step(0, 24, NAN, false, s); OK(b.fan && !b.mist); b.step(M, 24, 0, false, s); OK(b.fan && !b.mist); }
  { Brain b; int runs = 0; for (uint32_t m = 0; m < 120; m++) { b.step(m * M, 24, 30, false, s); runs += b.mist; }  // empty tank
    OK(runs <= 45); OK(runs >= 30); b.step(20 * M, 24, 30, false, s); }
  { Brain b; for (uint32_t m = 0; m <= 16; m++) b.step(m * M, 24, 30, false, s);
    OK(!b.mist && b.status == Status::MIST_NOT_WORKING); }
  { Brain b; for (uint32_t m = 0; m <= 10; m++) b.step(m * M, 34, 50, false, s);
    OK(b.fan && b.status == Status::TOO_HOT); }
  { Brain b; Settings x; x.min_rh = 62; b.step(0, 24, 50, false, x); OK(!b.mist && b.status == Status::CHECK_SETTINGS);
    x.min_rh = NAN; b.step(M, 24, 50, false, x); OK(!b.mist); }
  { Brain b; uint32_t t0 = 0xFFFFFFFFu - M; b.step(t0, 24, 30, false, s); OK(b.mist);                                // clock rollover
    for (uint32_t m = 1; m <= 16; m++) b.step(t0 + m * M, 24, 30, false, s);
    OK(!b.mist); }
  OK(std::fabs(vpd(25, 60, 25) - 1.267f) < 0.01f); OK(std::fabs(vpd(25, 60, NAN) - 1.267f) < 0.01f); OK(std::isnan(vpd(NAN, 60, 25)));

  // A pretend tent for three days: lights heat it, plants wet it, fan and mist push back.
  { Brain b; float t = 22, rh = 55; int flips = 0, both = 0, out = 0; bool f = false, w = false;
    for (uint32_t m = 0; m < 3 * 1440; m++) { bool light = m % 1440 < 1080;
      t += (light ? .16f : 0) - (t - 21) * (b.fan ? .06f : .012f);
      rh += (light ? .20f : .05f) - (rh - 42) * (b.fan ? .05f : .006f) + (b.mist ? .9f : 0);
      b.step(m * M, t, rh, false, s); flips += (b.fan != f) + (b.mist != w); f = b.fan; w = b.mist; both += f && w;
      if (m > 60 && (t > 30 || rh > 72 || rh < 38)) out++; }
    std::printf("3 day tent: %d switches, %d minutes out of range\n", flips, out);
    OK(both == 0); OK(out == 0); OK(flips < 3 * 24 * 12); }
  std::printf("%d checks, %d failed\n", n, bad); return bad != 0;
}
