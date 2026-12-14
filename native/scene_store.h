#pragma once
#include "core.h"

// BIG8 is the little-endian Windows x64 layout used by the existing editor.
static_assert(sizeof(Object) == 52 && sizeof(Scene) == 6668,
              "BIG8 layout changed");

enum class SaveResult { ok, invalid, create, write, flush, close, replace };

template <class File>
SaveResult saveScene(File &file, const Scene &scene, unsigned maxKind = 1) {
  if (!valid(scene, maxKind))
    return SaveResult::invalid;
  if (!file.create())
    return SaveResult::create;
  SaveResult result = SaveResult::ok;
  if (!file.write(scene))
    result = SaveResult::write;
  else if (!file.flush())
    result = SaveResult::flush;
  if (!file.close() && result == SaveResult::ok)
    result = SaveResult::close;
  if (result == SaveResult::ok && !file.replace())
    result = SaveResult::replace;
  if (result != SaveResult::ok)
    file.discard();
  return result;
}

template <class File>
bool loadScene(File &file, Scene &live, Scene &scratch, unsigned maxKind = 1) {
  if (&live == &scratch || !file.readExact(scratch) || !valid(scratch, maxKind))
    return false;
  if (!scratch.count)
    scratch.selected = 0;
  live = scratch;
  return true;
}
