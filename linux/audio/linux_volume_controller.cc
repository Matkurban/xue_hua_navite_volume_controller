#include "audio/linux_volume_controller.h"

#include <glib.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <string>

#include "audio/linux_audio_backend_detector.h"
#include "audio/linux_command_runner.h"

namespace xue_hua_navite_volume_controller {

namespace {

double g_fallback_volume = 0.5;
bool g_fallback_muted = false;

bool ParseFirstPercentage(const std::string& text, double* out_volume) {
  size_t pct_pos = text.find('%');
  if (pct_pos == std::string::npos) return false;
  size_t start = pct_pos;
  while (start > 0 &&
         std::isdigit(static_cast<unsigned char>(text[start - 1]))) {
    --start;
  }
  if (start >= pct_pos) return false;
  int pct = std::atoi(text.substr(start, pct_pos - start).c_str());
  *out_volume = std::clamp(pct / 100.0, 0.0, 1.0);
  return true;
}

}  // namespace

void LinuxVolumeController::QueryVolumeAndMute(double* out_volume,
                                               bool* out_muted) {
  LinuxAudioBackend backend = LinuxAudioBackendDetector::Detect();
  if (backend == LinuxAudioBackend::kPactl) {
    std::string vol_out;
    if (LinuxCommandRunner::Run({"pactl", "get-sink-volume", "@DEFAULT_SINK@"},
                                &vol_out)) {
      ParseFirstPercentage(vol_out, out_volume);
    }
    std::string mute_out;
    LinuxCommandRunner::Run({"pactl", "get-sink-mute", "@DEFAULT_SINK@"},
                            &mute_out);
    *out_muted =
        (mute_out.find("yes") != std::string::npos) || (*out_volume <= 0.0001);
    return;
  }

  if (backend == LinuxAudioBackend::kWpctl) {
    std::string out;
    if (LinuxCommandRunner::Run(
            {"wpctl", "get-volume", "@DEFAULT_AUDIO_SINK@"}, &out)) {
      size_t colon = out.find(':');
      if (colon != std::string::npos) {
        gchar* end_ptr = nullptr;
        double val = g_ascii_strtod(out.substr(colon + 1).c_str(), &end_ptr);
        if (end_ptr != nullptr) {
          *out_volume = std::clamp(val, 0.0, 1.0);
        }
      }
      *out_muted =
          (out.find("MUTED") != std::string::npos) || (*out_volume <= 0.0001);
      return;
    }
  }

  if (backend == LinuxAudioBackend::kAmixer) {
    std::string out;
    if (LinuxCommandRunner::Run({"amixer", "get", "Master"}, &out)) {
      ParseFirstPercentage(out, out_volume);
      *out_muted =
          (out.find("[off]") != std::string::npos) || (*out_volume <= 0.0001);
      return;
    }
  }

  *out_volume = g_fallback_volume;
  *out_muted = g_fallback_muted;
}

void LinuxVolumeController::ApplyVolume(double target_volume) {
  double clamped = std::clamp(target_volume, 0.0, 1.0);
  int pct = static_cast<int>(std::round(clamped * 100.0));
  g_fallback_volume = clamped;
  if (clamped > 0.0001) {
    g_fallback_muted = false;
  }

  LinuxAudioBackend backend = LinuxAudioBackendDetector::Detect();
  if (backend == LinuxAudioBackend::kPactl) {
    if (clamped > 0.0001) {
      LinuxCommandRunner::Run({"pactl", "set-sink-mute", "@DEFAULT_SINK@", "0"});
    }
    std::string pct_arg = std::to_string(pct) + "%";
    LinuxCommandRunner::Run(
        {"pactl", "set-sink-volume", "@DEFAULT_SINK@", pct_arg});
  } else if (backend == LinuxAudioBackend::kWpctl) {
    if (clamped > 0.0001) {
      LinuxCommandRunner::Run(
          {"wpctl", "set-mute", "@DEFAULT_AUDIO_SINK@", "0"});
    }
    gchar vol_buf[G_ASCII_DTOSTR_BUF_SIZE];
    g_ascii_formatd(vol_buf, sizeof(vol_buf), "%.2f", clamped);
    LinuxCommandRunner::Run(
        {"wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", vol_buf});
  } else if (backend == LinuxAudioBackend::kAmixer) {
    std::string pct_arg = std::to_string(pct) + "%";
    LinuxCommandRunner::Run({"amixer", "set", "Master", pct_arg, "unmute"});
  }
}

void LinuxVolumeController::ApplyMute(bool muted) {
  g_fallback_muted = muted;
  LinuxAudioBackend backend = LinuxAudioBackendDetector::Detect();
  if (backend == LinuxAudioBackend::kPactl) {
    LinuxCommandRunner::Run(
        {"pactl", "set-sink-mute", "@DEFAULT_SINK@", muted ? "1" : "0"});
  } else if (backend == LinuxAudioBackend::kWpctl) {
    LinuxCommandRunner::Run(
        {"wpctl", "set-mute", "@DEFAULT_AUDIO_SINK@", muted ? "1" : "0"});
  } else if (backend == LinuxAudioBackend::kAmixer) {
    LinuxCommandRunner::Run(
        {"amixer", "set", "Master", muted ? "mute" : "unmute"});
  }
}

}  // namespace xue_hua_navite_volume_controller
