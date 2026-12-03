// Fuzzes rtabmap::util3d::loadScan(): the laser scan file reader used by the CameraImages
// scan source and the tools (KITTI .bin read by rtabmap itself; .pcd/.ply read through PCL,
// then converted by rtabmap's laserScanFromPointCloud). Byte 0 selects the file extension,
// since loadScan dispatches on it.
#include "common.h"
#include <rtabmap/core/util3d.h>
#include <rtabmap/core/LaserScan.h>

extern "C" int LLVMFuzzerInitialize(int *, char ***) { quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  static const char *exts[] = {".bin", ".pcd", ".ply"};
  std::string path = write_temp(data + 1, size - 1, exts[data[0] % 3]);
  if (path.empty()) return 0;
  try {
    rtabmap::LaserScan scan = rtabmap::util3d::loadScan(path);
    volatile int n = scan.size();
    (void)n;
  } catch (const UException &) {
  } catch (const cv::Exception &) {
  }
  unlink(path.c_str());
  return 0;
}
