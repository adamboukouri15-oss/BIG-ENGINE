#include "render_math.h"
#include "runtime.h"
#include <cassert>
#include <cstdio>
int main() {
  RuntimeClock clock;
  unsigned ticks = 0;
  for (int i = 0; i < 1000; i++)
    ticks += clock.advance(1);
  assert(ticks == 60 && clock.remainder == 0);
  assert(clock.advance(~0ull) == 6);
  clock.advance(16);
  clock.reset();
  assert(!clock.advance(1));
  Scene s{};
  demo(s);
  PhysicsWorld world{};
  resetPhysics(world, s);
  for (int i = 0; i < 10; i++)
    clock.simulate(world, s, {}, 100);
  assert(s.obj[0].y == .5f);
  Camera c = makeCamera(800, 600, 0, 0, 12, 0, 0);
  auto &o = s.obj[0];
  o.x = 100;
  assert(outsideView(c, o));
  o.x = 0;
  o.z = 20;
  assert(outsideView(c, o));
  o.z = 12;
  assert(!outsideView(c, o));
  o.z = 0;
  o.x = 12;
  o.sx = 12;
  assert(!outsideView(c, o));
  unsigned visible = 0;
  for (int a = 0; a < 360; a += 7)
    for (int i = -50; i <= 50; i++) {
      c = makeCamera(360, 720, a, 35, 12, 0, 0);
      o.x = i;
      o.z = i % 11;
      o.angle = a * 13;
      for (int j = 0; j < 8; j++) {
        Vec corner = {j & 1 ? .5f : -.5f, j & 2 ? .5f : -.5f,
                      j & 4 ? .5f : -.5f};
        Screen p;
        if (project(c, cameraPoint(c, objectPoint(o, corner)), p) && p.x >= 0 &&
            p.y >= 0 && p.x < 360 && p.y < 720) {
          assert(!outsideView(c, o));
          ++visible;
        }
      }
    }
  assert(visible > 100);
  printf("Runtime timing and %u visible corners passed\n", visible);
}
