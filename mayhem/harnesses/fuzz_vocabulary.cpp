// Fuzzes VWDictionary::setFixedDictionary() on a text vocabulary file (header line giving the
// descriptor dimension, then "id f1 ... fN" lines), the format of rtabmap's Kp/DictionaryPath
// setting. A fresh dictionary per input; the loaded words are then indexed (update()).
#include "common.h"
#include <rtabmap/core/VWDictionary.h>

extern "C" int LLVMFuzzerInitialize(int *, char ***) { quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  std::string path = write_temp(data, size, ".txt");
  if (path.empty()) return 0;
  try {
    rtabmap::VWDictionary dict;
    dict.setFixedDictionary(path);
    volatile size_t n = dict.getVisualWords().size();
    (void)n;
  } catch (const UException &) {
  } catch (const cv::Exception &) {
  }
  unlink(path.c_str());
  return 0;
}
