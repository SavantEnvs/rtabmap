// Fuzzes the binary calibration deserializers stored in map databases:
// CameraModel::deserialize and StereoCameraModel::deserialize. Byte 0 picks which.
#include "common.h"
#include <rtabmap/core/CameraModel.h>
#include <rtabmap/core/StereoCameraModel.h>

extern "C" int LLVMFuzzerInitialize(int *, char ***) { quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  const bool stereo = data[0] & 1;
  data++; size--;
  try {
    if (stereo) {
      rtabmap::StereoCameraModel m;
      if (m.deserialize(data, (unsigned int)size)) {
        volatile double v = m.baseline() + m.left().fx() + m.right().cy();
        (void)v;
        (void)m.isValidForProjection();
        (void)m.serialize();
      }
    } else {
      rtabmap::CameraModel m;
      if (m.deserialize(data, (unsigned int)size)) {
        volatile double v = m.fx() + m.fy() + m.cx() + m.cy();
        (void)v;
        (void)m.isValidForProjection();
        (void)m.isValidForRectification();
        (void)m.serialize();
      }
    }
  } catch (const UException &) {
  } catch (const cv::Exception &) {
  }
  return 0;
}
