// Fuzzes rtabmap::uncompressData()/uncompressString(): zlib blobs whose trailer encodes the
// rows/cols/type of the cv::Mat to rebuild (descriptors, scans, user data in a map database).
#include "common.h"
#include <rtabmap/core/Compression.h>

extern "C" int LLVMFuzzerInitialize(int *, char ***) { quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  try {
    cv::Mat m = rtabmap::uncompressData(data, (unsigned long)size);
    if (!m.empty()) {
      volatile size_t t = m.total() * m.elemSize();
      (void)t;
    }
  } catch (const UException &) {
  } catch (const cv::Exception &) {
  }
  try {
    cv::Mat bytes(1, (int)size, CV_8UC1, const_cast<uint8_t *>(data));
    std::string s = rtabmap::uncompressString(bytes);
    (void)s;
  } catch (const UException &) {
  } catch (const cv::Exception &) {
  }
  return 0;
}
