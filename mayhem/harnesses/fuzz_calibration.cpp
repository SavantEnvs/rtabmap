// Fuzzes the calibration file loaders: CameraModel::load() (mono YAML: camera_matrix,
// distortion, rectification/projection matrices, local_transform) and StereoCameraModel::load()
// (left/right calibrations plus the <name>_pose.yaml rotation/translation/essential/fundamental
// matrices). The input is written as all three files of one stereo camera, so a single YAML can
// drive both the per-camera parser and the stereo pose parser.
#include "common.h"
#include <rtabmap/core/CameraModel.h>
#include <rtabmap/core/StereoCameraModel.h>

extern "C" int LLVMFuzzerInitialize(int *, char ***) { quiet_logger(); return 0; }

static bool write_file(const std::string &path, const uint8_t *data, size_t size) {
  FILE *f = fopen(path.c_str(), "wb");
  if (!f) return false;
  bool ok = fwrite(data, 1, size, f) == size;
  fclose(f);
  return ok;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  const char *tmp = getenv("TMPDIR");
  std::string dir = std::string(tmp && *tmp ? tmp : "/tmp") + "/rtabmap_calib_XXXXXX";
  if (!mkdtemp(&dir[0])) return 0;
  const char *names[] = {"/cam_left.yaml", "/cam_right.yaml", "/cam_pose.yaml"};
  bool ok = true;
  for (const char *n : names) ok = ok && write_file(dir + n, data, size);
  if (ok) {
    try {
      rtabmap::StereoCameraModel stereo;
      // ignoreStereoTransform=false: also parse cam_pose.yaml; initRectificationMaps=true as
      // the camera drivers call it.
      if (stereo.load(dir, "cam", false, true)) {
        volatile bool valid = stereo.isValidForProjection();
        (void)valid;
      }
    } catch (const UException &) {
    } catch (const cv::Exception &) {
    }
  }
  for (const char *n : names) unlink((dir + n).c_str());
  rmdir(dir.c_str());
  return 0;
}
