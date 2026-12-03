// Fuzzes rtabmap::uncompressImage(): the decoder for every image/depth blob stored in a map
// database (PNG/JPEG via cv::imdecode, RVL depth codec, inverse-depth formats).
#include "common.h"
#include <rtabmap/core/Compression.h>

extern "C" int LLVMFuzzerInitialize(int *, char ***) { quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  try {
    std::string fmt = rtabmap::compressedDepthFormat(data, size);
    cv::Mat img = rtabmap::uncompressImage(data, size);
    if (!img.empty()) {
      volatile size_t t = img.total() * img.elemSize();
      (void)t; (void)fmt;
    }
  } catch (const UException &) {
  } catch (const cv::Exception &) {
  }
  return 0;
}
