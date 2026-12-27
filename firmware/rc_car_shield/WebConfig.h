#pragma once

// Copy WebConfig.local.h.example to WebConfig.local.h and edit it locally.
// Missing configuration leaves Wi-Fi/web disabled; driving still works.
#if __has_include("WebConfig.local.h")
#include "WebConfig.local.h"
#else
namespace WebConfig {
constexpr const char* kSsid = "";
constexpr const char* kWifiPassword = "";
constexpr const char* kWebPassword = "";
}
#endif

namespace WebConfig {
constexpr const char* kHostname = "rc-car";
constexpr const char* kWebUser = "admin";
}
