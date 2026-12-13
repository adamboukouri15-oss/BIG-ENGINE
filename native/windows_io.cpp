#include <cassert>
#include <windows.h>

#include "win_scene.h"

// Run in a disposable directory on the Windows CI worker.
int main() {
  WinSceneFile file{L"scene-\u0628.bign"};
  Scene s{}, live{}, scratch{};
  demo(s);
  assert(saveScene(file, s) == SaveResult::ok);
  assert(loadScene(file, live, scratch) && live.count == 3);
  erase(s);
  HANDLE lock = CreateFileW(file.path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                            OPEN_EXISTING, 0, nullptr);
  assert(lock != INVALID_HANDLE_VALUE);
  assert(saveScene(file, s) == SaveResult::replace);
  CloseHandle(lock);
  assert(loadScene(file, live, scratch) && live.count == 3);
  assert(saveScene(file, s) == SaveResult::ok);
  assert(loadScene(file, live, scratch) && live.count == 2);
  HANDLE truncate = CreateFileW(file.path, GENERIC_WRITE, 0, nullptr,
                                TRUNCATE_EXISTING, 0, nullptr);
  assert(truncate != INVALID_HANDLE_VALUE);
  CloseHandle(truncate);
  assert(!loadScene(file, live, scratch) && live.count == 2);
  assert(DeleteFileW(file.path));
}
