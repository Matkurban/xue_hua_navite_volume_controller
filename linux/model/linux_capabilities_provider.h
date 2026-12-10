#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_CAPABILITIES_PROVIDER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_CAPABILITIES_PROVIDER_H_

#include <flutter_linux/flutter_linux.h>

namespace xue_hua_navite_volume_controller {

class LinuxCapabilitiesProvider {
 public:
  static FlValue* BuildCapabilitiesMap();
  static FlMethodResponse* BuildCapabilitiesResponse();
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_CAPABILITIES_PROVIDER_H_
