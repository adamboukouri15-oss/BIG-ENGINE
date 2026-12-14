#pragma once
#include "mesh_project.h"
#include "win_scene.h"
struct WinProject : WinSceneFile {
  Library *assets;
  MeshProject buffer;
  bool write(const Scene &s) {
    if (!buffer.pack(s, *assets))
      return false;
    unsigned long n = 0;
    return WriteFile(handle, &buffer, buffer.bytes(), &n, nullptr) &&
           n == buffer.bytes();
  }
  bool readExact(Scene &scratch) {
    handle = CreateFileW(path, 0x80000000, 1, nullptr, 3, 0x80, nullptr);
    if (handle == (void *)-1)
      return false;
    unsigned long high = 0, bytes = 0, size = GetFileSize(handle, &high);
    bool ok = !high && size >= sizeof(LegacyScene) && size <= MeshProject::capacity() &&
              ReadFile(handle, &buffer, size, &bytes, nullptr) && bytes == size;
    if (!close() || !ok || !buffer.unpack(size, *assets))
      return false;
    scratch = buffer.loaded;
    return true;
  }
};
