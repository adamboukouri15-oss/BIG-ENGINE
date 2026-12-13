#include "scene_store.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>
struct FaultFile {
  SaveResult fault;
  bool created = false, closed = false, replaced = false, discarded = false;
  Scene data{};
  bool create() { return created = fault != SaveResult::create; }
  bool write(const Scene &s) {
    data = s;
    return fault != SaveResult::write;
  }
  bool flush() { return fault != SaveResult::flush; }
  bool close() {
    closed = true;
    return fault != SaveResult::close;
  }
  bool replace() {
    assert(closed);
    return replaced = fault != SaveResult::replace;
  }
  void discard() {
    assert(created && closed);
    discarded = true;
  }
  bool readExact(Scene &s) {
    s = data;
    return replaced;
  }
};
int main() {
  Scene s{}, scratch{}, live{};
  demo(s);
  for (auto error : {SaveResult::create, SaveResult::write, SaveResult::flush,
                     SaveResult::close, SaveResult::replace}) {
    FaultFile file{error};
    assert(saveScene(file, s) == error && !file.replaced);
    assert(file.discarded == (error != SaveResult::create));
  }
  FaultFile file{SaveResult::ok};
  assert(!loadScene(file, live, scratch) && live.count == 0);
  assert(saveScene(file, s) == SaveResult::ok && !file.discarded);
  assert(loadScene(file, live, scratch) && live.count == 3);
  file.data.count = 129;
  assert(!loadScene(file, live, scratch) && live.count == 3);
  file.data = s;
  file.data.obj[0].x = std::numeric_limits<float>::quiet_NaN();
  assert(!loadScene(file, live, scratch) && live.obj[0].x == -1);
  FaultFile invalid{};
  assert(saveScene(invalid, file.data) == SaveResult::invalid &&
         !invalid.created);
  file.data.count = 0;
  file.data.selected = 100;
  assert(loadScene(file, live, scratch) && live.selected == 0);
  puts("BIG8 validation and save failure tests passed");
}
