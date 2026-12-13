#include <atomic>
#include "core.h"
#include "physics.h"
#include "render_math.h"
#include <chrono>
#include <cstdio>

static volatile float sink;
int main() {
  Scene s{};
  s.magic = MAGIC;
  while (s.count < 128) {
    add(s, 0);
    auto &o = s.obj[s.selected];
    o.x = float(int(s.selected) - 64) * 2;
    o.angle = float(s.selected);
  }
  using Clock = std::chrono::steady_clock;
  Camera c = makeCamera(1280, 720, 0, 20, 12, 0, 0);
  for (int pass = 0; pass < 2; pass++) {
    auto begin = Clock::now();
    int objects = 0;
    float total = 0;
    for (int i = 0; i < 10000; i++) {
      c.panx = float(i % 20) * .01f;
      for (auto &o : s.obj) {
        if (pass && outsideView(c, o))
          continue;
        ++objects;
        for (int j = 0; j < 8; j++) {
          Vec corner = {j & 1 ? .5f : -.5f, j & 2 ? .5f : -.5f,
                        j & 4 ? .5f : -.5f};
          Vec p = cameraPoint(c, objectPoint(o, corner));
          total += p.x + p.y + p.z;
        }
      }
    }
    sink = total;
    printf("cull=%d objects=%d elapsed=%.3f ms\n", pass, objects,
           std::chrono::duration<double, std::milli>(Clock::now() - begin)
               .count());
  }
  PhysicsWorld world{};
  auto begin = Clock::now();
  for (int i = 0; i < 1000; i++) {
    std::atomic_signal_fence(std::memory_order_seq_cst);
    physicsStep(world, s, {}, 1.f / 60);
    sink = float(world.contacts);
  }
  printf(
      "static physics 1000 ticks %.3f ms\n",
      std::chrono::duration<double, std::milli>(Clock::now() - begin).count());
}
