#include "model/windows_capabilities_provider.h"

#include <string>

namespace xue_hua_navite_volume_controller {

flutter::EncodableMap WindowsCapabilitiesProvider::BuildCapabilitiesMap() {
  flutter::EncodableMap map;
  map[flutter::EncodableValue("platform")] =
      flutter::EncodableValue(std::string("windows"));
  map[flutter::EncodableValue("supportsSystemVolumeControl")] =
      flutter::EncodableValue(true);
  map[flutter::EncodableValue("supportsMuteControl")] =
      flutter::EncodableValue(true);
  map[flutter::EncodableValue("supportsVolumeChangeListening")] =
      flutter::EncodableValue(true);
  map[flutter::EncodableValue("supportsHardwareButtonInterception")] =
      flutter::EncodableValue(false);
  map[flutter::EncodableValue("supportsSystemUIControl")] =
      flutter::EncodableValue(false);
  map[flutter::EncodableValue("supportsMultipleStreamTypes")] =
      flutter::EncodableValue(false);
  map[flutter::EncodableValue("supportsRingerMode")] =
      flutter::EncodableValue(false);
  map[flutter::EncodableValue("supportsAudioDeviceListing")] =
      flutter::EncodableValue(true);
  map[flutter::EncodableValue("supportsDeviceSelection")] =
      flutter::EncodableValue(true);
  map[flutter::EncodableValue("supportsAppVolumeControl")] =
      flutter::EncodableValue(true);

  flutter::EncodableList streams = {flutter::EncodableValue("media")};
  map[flutter::EncodableValue("supportedStreams")] =
      flutter::EncodableValue(streams);
  map[flutter::EncodableValue("audioBackend")] = flutter::EncodableValue(
      std::string("Windows CoreAudio (MMDeviceAPI / IAudioEndpointVolume)"));

  flutter::EncodableList notes = {
      flutter::EncodableValue(std::string(
          "Controls system master volume and dB attenuation via IAudioEndpointVolume.")),
      flutter::EncodableValue(std::string(
          "Supports independent per-application volume via ISimpleAudioVolume (getAppVolume / setAppVolume).")),
      flutter::EncodableValue(std::string(
          "Supports enumerating and switching active audio output endpoints."))};
  map[flutter::EncodableValue("platformNotes")] =
      flutter::EncodableValue(notes);
  return map;
}

}  // namespace xue_hua_navite_volume_controller
