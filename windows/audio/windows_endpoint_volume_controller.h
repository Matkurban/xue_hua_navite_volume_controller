#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_AUDIO_WINDOWS_ENDPOINT_VOLUME_CONTROLLER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_AUDIO_WINDOWS_ENDPOINT_VOLUME_CONTROLLER_H_

#include <flutter/encodable_value.h>

#include <mutex>
#include <string>

namespace xue_hua_navite_volume_controller {

class WindowsEndpointVolumeController {
 public:
  double ReadMasterVolume();
  bool ReadMasterMuted();
  flutter::EncodableMap BuildVolumeStateMap(const std::string &stream_name);
  flutter::EncodableMap WriteMasterVolume(double target_volume,
                                          const std::string &stream_name,
                                          double *out_old_volume);
  flutter::EncodableMap WriteMasterMuted(bool muted,
                                         const std::string &stream_name,
                                         double *out_old_volume);
  double ReadProcessAppVolume();
  double WriteProcessAppVolume(double target_volume);

  double GetLastKnownVolume();
  void SetLastKnownVolume(double volume);

 private:
  std::mutex state_mutex_;
  double pre_mute_volume_ = 0.5;
  double last_known_volume_ = 0.5;
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_AUDIO_WINDOWS_ENDPOINT_VOLUME_CONTROLLER_H_
