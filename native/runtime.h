#pragma once
#include "core.h"
#include "physics.h"

// Accumulate exact 1/1000 steps. Drop excess time after a stall.
struct RuntimeClock {
  unsigned remainder = 0;
  void reset() { remainder = 0; }
  unsigned advance(unsigned long long milliseconds) {
    remainder += 60 * unsigned(milliseconds > 100 ? 100 : milliseconds);
    unsigned ticks = remainder / 1000;
    remainder %= 1000;
    return ticks;
  }
  void simulate(PhysicsWorld &world, Scene &scene,
                const PhysicsSettings &settings,
                unsigned long long milliseconds) {
    unsigned ticks = advance(milliseconds);
    for (unsigned i = 0; i < ticks; ++i)
      physicsStep(world, scene, settings, 1.f / 60);
  }
};
