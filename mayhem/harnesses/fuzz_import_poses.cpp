// Fuzzes rtabmap::graph::importPoses(): the pose/graph file readers (raw, RGBD-SLAM, KITTI,
// TORO, NewCollege, Malaga, St Lucia, Karlsruhe, EuRoC, ...). Byte 0 selects the format.
#include "common.h"
#include <rtabmap/core/Graph.h>
#include <rtabmap/core/Link.h>

extern "C" int LLVMFuzzerInitialize(int *, char ***) { quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  int format = data[0] % 13;
  std::string path = write_temp(data + 1, size - 1, ".txt");
  if (path.empty()) return 0;
  try {
    std::map<int, rtabmap::Transform> poses;
    std::multimap<int, rtabmap::Link> constraints;
    std::map<int, double> stamps;
    rtabmap::graph::importPoses(path, format, poses, &constraints, &stamps);
  } catch (const UException &) {
  } catch (const cv::Exception &) {
  }
  unlink(path.c_str());
  return 0;
}
