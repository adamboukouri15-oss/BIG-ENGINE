#pragma once
#include "scene_store.h"

// Single UI thread. CREATE_NEW means a leftover file is never overwritten.
// Keep the temporary file on the destination volume so commit is a rename.
struct WinSceneFile {
  const wchar_t *path;
  wchar_t temp[1060];
  void *handle;
  bool create() {
    unsigned n = 0;
    while (path[n] && n < 1024) {
      temp[n] = path[n];
      ++n;
    }
    if (!n || n >= 1024)
      return false;
    temp[n++] = L'.';
    auto pid = GetCurrentProcessId();
    do {
      temp[n++] = L'0' + pid % 10;
      pid /= 10;
    } while (pid);
    const wchar_t suffix[] = L".tmp";
    for (unsigned i = 0; i < 5; ++i)
      temp[n + i] = suffix[i];
    handle = CreateFileW(temp, 0x40000000, 0, nullptr, 1, 0x80, nullptr);
    return handle != (void *)-1;
  }
  bool write(const Scene &value) {
    unsigned long bytes = 0;
    return WriteFile(handle, &value, sizeof(value), &bytes, nullptr) &&
           bytes == sizeof(value);
  }
  bool flush() { return FlushFileBuffers(handle); }
  bool close() { return CloseHandle(handle); }
  bool replace() {
    return MoveFileExW(temp, path, 1 | 8);
  } // replace existing, write through
  void discard() { DeleteFileW(temp); }
  bool readExact(Scene &value) {
    handle = CreateFileW(path, 0x80000000, 1, nullptr, 3, 0x80, nullptr);
    if (handle == (void *)-1)
      return false;
    unsigned long high = 0, bytes = 0;
    bool ok = GetFileSize(handle, &high) == sizeof(value) && !high &&
              ReadFile(handle, &value, sizeof(value), &bytes, nullptr) &&
              bytes == sizeof(value);
    return close() && ok;
  }
};
