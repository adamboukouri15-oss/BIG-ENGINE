#include "editor_fields.h"
#include <cassert>
#include <cstdio>
int main() {
  Scene s{};
  demo(s);
  auto &o = s.obj[0];
  assert(editField(o, 0, "-1.25") && o.x == -1.25f);
  assert(!editField(o, 0, "-10x") && !editField(o, 0, "NaN") &&
         !editField(o, 0, "1e90"));
  assert(!editField(o, 6, "0") && !editField(o, 1, "1000.1") &&
         !editField(o, 7, "1"));
  assert(editField(o, 4, ".1") && valid(s));
  puts("Numeric transform bounds passed");
}
