#include "model/linux_capabilities_provider.h"

#include "audio/linux_audio_backend_detector.h"

namespace xue_hua_navite_volume_controller {

FlValue* LinuxCapabilitiesProvider::BuildCapabilitiesMap() {
  LinuxAudioBackend backend = LinuxAudioBackendDetector::Detect();

  FlValue* cap = fl_value_new_map();
  fl_value_set_string_take(cap, "platform", fl_value_new_string("linux"));
  fl_value_set_string_take(cap, "supportsSystemVolumeControl",
                           fl_value_new_bool(TRUE));
  fl_value_set_string_take(cap, "supportsMuteControl",
                           fl_value_new_bool(TRUE));
  fl_value_set_string_take(cap, "supportsVolumeChangeListening",
                           fl_value_new_bool(TRUE));
  fl_value_set_string_take(cap, "supportsHardwareButtonInterception",
                           fl_value_new_bool(FALSE));
  fl_value_set_string_take(cap, "supportsSystemUIControl",
                           fl_value_new_bool(FALSE));
  fl_value_set_string_take(cap, "supportsMultipleStreamTypes",
                           fl_value_new_bool(FALSE));
  fl_value_set_string_take(cap, "supportsRingerMode",
                           fl_value_new_bool(FALSE));
  fl_value_set_string_take(cap, "supportsAudioDeviceListing",
                           fl_value_new_bool(TRUE));
  fl_value_set_string_take(
      cap, "supportsDeviceSelection",
      fl_value_new_bool(backend == LinuxAudioBackend::kPactl));
  fl_value_set_string_take(cap, "supportsAppVolumeControl",
                           fl_value_new_bool(FALSE));

  g_autoptr(FlValue) streams = fl_value_new_list();
  fl_value_append_take(streams, fl_value_new_string("media"));
  fl_value_set_string(cap, "supportedStreams", streams);
  fl_value_set_string_take(
      cap, "audioBackend",
      fl_value_new_string(LinuxAudioBackendDetector::DisplayName(backend)));

  g_autoptr(FlValue) notes = fl_value_new_list();
  fl_value_append_take(
      notes,
      fl_value_new_string(
          "Automatically detects PipeWire (wpctl), PulseAudio (pactl), or ALSA (amixer) at runtime without requiring extra compile-time libraries."));
  fl_value_set_string(cap, "platformNotes", notes);
  return cap;
}

FlMethodResponse* LinuxCapabilitiesProvider::BuildCapabilitiesResponse() {
  g_autoptr(FlValue) cap = BuildCapabilitiesMap();
  return FL_METHOD_RESPONSE(fl_method_success_response_new(cap));
}

}  // namespace xue_hua_navite_volume_controller
