// Shared helpers for the rtabmap harnesses.
#pragma once
#include <rtabmap/utilite/ULogger.h>
#include <rtabmap/utilite/UException.h>
#include <opencv2/core/core.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>

// UASSERT/UFATAL in rtabmap throw UException (utilite ULogger.cpp) instead of aborting: that is
// the library's documented error path, so harnesses catch it. Logging is disabled once, globally,
// and never changed per input.
static inline void quiet_logger() {
  ULogger::setType(ULogger::kTypeNoLog);
  ULogger::setLevel(ULogger::kFatal);
}

// Write the input to a fresh scratch file under $TMPDIR (fallback /tmp) with the given suffix.
static inline std::string write_temp(const uint8_t *data, size_t size, const char *suffix) {
  const char *tmp = getenv("TMPDIR");
  std::string path = std::string(tmp && *tmp ? tmp : "/tmp") + "/rtabmap_fuzz_XXXXXX" + suffix;
  int fd = mkstemps(&path[0], (int)strlen(suffix));
  if (fd < 0) return std::string();
  size_t off = 0;
  while (off < size) {
    ssize_t w = write(fd, data + off, size - off);
    if (w <= 0) break;
    off += (size_t)w;
  }
  close(fd);
  return path;
}
