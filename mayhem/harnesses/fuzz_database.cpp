// Fuzzes the SQLite map database reader (DBDriverSqlite3): open the input as a .db read-only,
// then load parameters, nodes, links, node data (compressed images/scans/calibrations) and
// the visual word dictionary — the path every rtabmap tool takes on a user-supplied .db.
#include "common.h"
#include <rtabmap/core/DBDriver.h>
#include <rtabmap/core/Signature.h>
#include <rtabmap/core/VWDictionary.h>
#include <list>
#include <set>

extern "C" int LLVMFuzzerInitialize(int *, char ***) { quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  std::string path = write_temp(data, size, ".db");
  if (path.empty()) return 0;
  rtabmap::DBDriver *driver = rtabmap::DBDriver::create();
  try {
    if (driver->openConnection(path, false, true)) {
      rtabmap::ParametersMap params = driver->getLastParameters();
      (void)params;
      std::set<int> ids;
      driver->getAllNodeIds(ids);
      std::list<int> idList;
      for (int id : ids) {
        if (idList.size() >= 16) break;
        idList.push_back(id);
      }
      std::list<rtabmap::Signature *> sigs;
      driver->loadSignatures(idList, sigs);
      driver->loadNodeData(sigs);
      for (rtabmap::Signature *s : sigs) {
        try {
          cv::Mat rgb, depth;
          rtabmap::LaserScan scan;
          s->sensorData().uncompressData(&rgb, &depth, &scan);
        } catch (const UException &) {
        } catch (const cv::Exception &) {
        }
        std::multimap<int, rtabmap::Link> links;
        driver->loadLinks(s->id(), links);
        delete s;
      }
      sigs.clear();
      std::multimap<int, rtabmap::Link> all;
      driver->getAllLinks(all);
      (void)driver->loadOptimizedPoses();
      rtabmap::VWDictionary dict;
      driver->load(dict);
    }
  } catch (const UException &) {
  } catch (const cv::Exception &) {
  }
  try {
    driver->closeConnection(false);
  } catch (const UException &) {
  }
  delete driver;
  unlink(path.c_str());
  return 0;
}
