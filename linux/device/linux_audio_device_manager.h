#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_AUDIO_DEVICE_MANAGER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_AUDIO_DEVICE_MANAGER_H_

#include <flutter_linux/flutter_linux.h>

#include <string>

namespace xue_hua_navite_volume_controller {

class LinuxAudioDeviceManager {
 public:
  static std::string ReadDefaultSinkName();
  static std::string ClassifyDeviceRoute(const std::string& identifier);
  static FlValue* ListOutputDevices(double fallback_volume,
                                    bool fallback_muted);
  static FlValue* GetCurrentOutputDevice(double fallback_volume,
                                         bool fallback_muted);
  static bool SetOutputDevice(const std::string& device_id);
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_AUDIO_DEVICE_MANAGER_H_
