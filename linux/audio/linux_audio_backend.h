#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_AUDIO_BACKEND_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_AUDIO_BACKEND_H_

namespace xue_hua_navite_volume_controller {

enum class LinuxAudioBackend {
  kWpctl,
  kPactl,
  kAmixer,
  kFallbackMemory,
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_AUDIO_BACKEND_H_
