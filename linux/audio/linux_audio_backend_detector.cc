#include "audio/linux_audio_backend_detector.h"

#include <string>

#include "audio/linux_command_runner.h"

namespace xue_hua_navite_volume_controller {

LinuxAudioBackend LinuxAudioBackendDetector::Detect() {
  static bool initialized = false;
  static LinuxAudioBackend cached = LinuxAudioBackend::kFallbackMemory;
  if (initialized) return cached;
  initialized = true;

  if (LinuxCommandRunner::CommandExists("pactl")) {
    std::string out;
    if (LinuxCommandRunner::Run({"pactl", "get-sink-volume", "@DEFAULT_SINK@"},
                                &out) &&
        !out.empty()) {
      cached = LinuxAudioBackend::kPactl;
      return cached;
    }
  }
  if (LinuxCommandRunner::CommandExists("wpctl")) {
    std::string out;
    if (LinuxCommandRunner::Run(
            {"wpctl", "get-volume", "@DEFAULT_AUDIO_SINK@"}, &out) &&
        !out.empty()) {
      cached = LinuxAudioBackend::kWpctl;
      return cached;
    }
  }
  if (LinuxCommandRunner::CommandExists("amixer")) {
    std::string out;
    if (LinuxCommandRunner::Run({"amixer", "get", "Master"}, &out) &&
        !out.empty()) {
      cached = LinuxAudioBackend::kAmixer;
      return cached;
    }
  }
  cached = LinuxAudioBackend::kFallbackMemory;
  return cached;
}

const char* LinuxAudioBackendDetector::DisplayName(LinuxAudioBackend backend) {
  switch (backend) {
    case LinuxAudioBackend::kPactl:
      return "Linux PulseAudio / PipeWire (pactl)";
    case LinuxAudioBackend::kWpctl:
      return "Linux PipeWire WirePlumber (wpctl)";
    case LinuxAudioBackend::kAmixer:
      return "Linux ALSA Mixer (amixer)";
    case LinuxAudioBackend::kFallbackMemory:
      return "Linux Software Mixer Fallback";
  }
  return "Linux Audio";
}

}  // namespace xue_hua_navite_volume_controller
