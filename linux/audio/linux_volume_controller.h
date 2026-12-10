#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_VOLUME_CONTROLLER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_VOLUME_CONTROLLER_H_

namespace xue_hua_navite_volume_controller {

class LinuxVolumeController {
 public:
  static void QueryVolumeAndMute(double* out_volume, bool* out_muted);
  static void ApplyVolume(double target_volume);
  static void ApplyMute(bool muted);
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_VOLUME_CONTROLLER_H_
