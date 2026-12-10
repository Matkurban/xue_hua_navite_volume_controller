#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_AUDIO_WINDOWS_AUDIO_DEVICE_MANAGER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_AUDIO_WINDOWS_AUDIO_DEVICE_MANAGER_H_

#include <flutter/encodable_value.h>

#include <string>

namespace xue_hua_navite_volume_controller {

class WindowsAudioDeviceManager {
 public:
  static std::string ClassifyDeviceRoute(const std::string &name);
  flutter::EncodableList ListOutputDevices();
  bool SelectDefaultOutputDevice(const std::string &device_id);
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_AUDIO_WINDOWS_AUDIO_DEVICE_MANAGER_H_
