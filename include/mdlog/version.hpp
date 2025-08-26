#pragma once // include this file at once
#include <string_view>

// avoid ODR
inline constexpr std::string_view MDLOG_APP_NAME = "mdlog";

// When building w/ CMake, specify version as cli argument like
// -DMDLOG_VERSION_MAJOR=0
#ifndef MDLOG_VERSION_MAJOR
#define MDLOG_VERSION_MAJOR 0
#endif

#ifndef MDLOG_VERSION_MINOR
#define MDLOG_VERSION_MINOR 1
#endif
#ifndef MDLOG_VERSION_PATCH
#define MDLOG_VERSION_PATCH 0
#endif

#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x)

inline constexpr std::string_view mdlog_version() {
  return STR(MDLOG_VERSION_MAJOR) "." STR(MDLOG_VERSION_MINOR) "." STR(
      MDLOG_VERSION_PATCH);
}
