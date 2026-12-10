#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_AUDIO_BACKEND_DETECTOR_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_AUDIO_BACKEND_DETECTOR_H_

#include "audio/linux_audio_backend.h"

namespace xue_hua_navite_volume_controller {

class LinuxAudioBackendDetector {
 public:
  static LinuxAudioBackend Detect();
  static const char* DisplayName(LinuxAudioBackend backend);
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_AUDIO_BACKEND_DETECTOR_H_
