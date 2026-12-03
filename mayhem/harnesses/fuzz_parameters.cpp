// Fuzzes rtabmap's text config/serialization parsers: Parameters::readINIStr (INI config),
// Parameters::deserialize ("k:v;k:v" strings stored in databases), Parameters::parse,
// Transform::fromString and Statistics::deserializeData.
#include "common.h"
#include <rtabmap/core/Parameters.h>
#include <rtabmap/core/Transform.h>
#include <rtabmap/core/Statistics.h>

extern "C" int LLVMFuzzerInitialize(int *, char ***) { quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  std::string s(reinterpret_cast<const char *>(data), size);
  try {
    rtabmap::ParametersMap ini;
    rtabmap::Parameters::readINIStr(s, ini);
    rtabmap::ParametersMap out;
    rtabmap::Parameters::parse(ini, out);
  } catch (const UException &) {
  }
  try {
    rtabmap::ParametersMap p = rtabmap::Parameters::deserialize(s);
    rtabmap::ParametersMap out;
    rtabmap::Parameters::parse(p, out);
    for (const auto &kv : p) {
      int i; float f; bool b;
      rtabmap::Parameters::parse(p, kv.first, i);
      rtabmap::Parameters::parse(p, kv.first, f);
      rtabmap::Parameters::parse(p, kv.first, b);
    }
  } catch (const UException &) {
  }
  try {
    if (rtabmap::Transform::canParseString(s)) {
      rtabmap::Transform t = rtabmap::Transform::fromString(s);
      if (!t.isNull()) {
        float r, p, y;
        t.getEulerAngles(r, p, y);
        (void)t.inverse();
      }
    }
  } catch (const UException &) {
  }
  try {
    std::map<std::string, float> st = rtabmap::Statistics::deserializeData(s);
    (void)st;
  } catch (const UException &) {
  }
  return 0;
}
