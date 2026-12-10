#include "device/linux_audio_device_manager.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sstream>
#include <string>

#include "audio/linux_audio_backend_detector.h"
#include "audio/linux_command_runner.h"

namespace xue_hua_navite_volume_controller {

namespace {

std::string Trim(const std::string& input) {
  size_t start = 0;
  while (start < input.size() &&
         std::isspace(static_cast<unsigned char>(input[start]))) {
    ++start;
  }
  size_t end = input.size();
  while (end > start &&
         std::isspace(static_cast<unsigned char>(input[end - 1]))) {
    --end;
  }
  return input.substr(start, end - start);
}

bool ParsePercentage(const std::string& text, double* out_volume) {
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

FlValue* BuildDeviceMap(const std::string& id, const std::string& name,
                        const std::string& route, bool is_default,
                        double volume, bool is_muted) {
  FlValue* dev = fl_value_new_map();
  fl_value_set_string_take(dev, "id", fl_value_new_string(id.c_str()));
  fl_value_set_string_take(dev, "name", fl_value_new_string(name.c_str()));
  fl_value_set_string_take(dev, "route", fl_value_new_string(route.c_str()));
  fl_value_set_string_take(dev, "isDefault", fl_value_new_bool(is_default));
  fl_value_set_string_take(dev, "isOutput", fl_value_new_bool(TRUE));
  fl_value_set_string_take(dev, "isInput", fl_value_new_bool(FALSE));
  fl_value_set_string_take(dev, "volume", fl_value_new_float(volume));
  fl_value_set_string_take(dev, "isMuted", fl_value_new_bool(is_muted));
  return dev;
}

}  // namespace

std::string LinuxAudioDeviceManager::ReadDefaultSinkName() {
  if (LinuxAudioBackendDetector::Detect() == LinuxAudioBackend::kPactl) {
    std::string out;
    if (LinuxCommandRunner::Run({"pactl", "get-default-sink"}, &out)) {
      std::string trimmed = Trim(out);
      if (!trimmed.empty()) return trimmed;
    }
  }
  return "Linux Default Audio Sink";
}

std::string LinuxAudioDeviceManager::ClassifyDeviceRoute(
    const std::string& identifier) {
  std::string lower = identifier;
  std::transform(lower.begin(), lower.end(), lower.begin(),
                 [](unsigned char c) {
                   return static_cast<char>(std::tolower(c));
                 });
  if (lower.find("bluez") != std::string::npos ||
      lower.find("bluetooth") != std::string::npos) {
    return "bluetooth";
  }
  if (lower.find("usb") != std::string::npos) {
    return "usb";
  }
  if (lower.find("hdmi") != std::string::npos ||
      lower.find("displayport") != std::string::npos) {
    return "hdmi";
  }
  if (lower.find("headphone") != std::string::npos ||
      lower.find("headset") != std::string::npos) {
    return "wiredHeadset";
  }
  return "speaker";
}

FlValue* LinuxAudioDeviceManager::ListOutputDevices(double fallback_volume,
                                                    bool fallback_muted) {
  FlValue* list = fl_value_new_list();
  std::string default_sink = ReadDefaultSinkName();

  if (LinuxAudioBackendDetector::Detect() == LinuxAudioBackend::kPactl) {
    std::string sinks_out;
    if (LinuxCommandRunner::Run({"pactl", "list", "sinks"}, &sinks_out) &&
        !sinks_out.empty()) {
      std::istringstream stream(sinks_out);
      std::string line;

      bool has_sink = false;
      std::string sink_id;
      std::string sink_desc;
      double sink_vol = fallback_volume;
      bool sink_muted = fallback_muted;
      bool parsed_volume = false;

      auto flush_sink = [&]() {
        if (!has_sink || sink_id.empty()) return;
        std::string display_name = sink_desc.empty() ? sink_id : sink_desc;
        std::string route = ClassifyDeviceRoute(sink_id + " " + display_name);
        bool is_default = (sink_id == default_sink);
        fl_value_append_take(
            list, BuildDeviceMap(sink_id, display_name, route, is_default,
                                 sink_vol, sink_muted || sink_vol <= 0.0001));
      };

      while (std::getline(stream, line)) {
        if (line.rfind("Sink #", 0) == 0) {
          flush_sink();
          has_sink = true;
          sink_id.clear();
          sink_desc.clear();
          sink_vol = fallback_volume;
          sink_muted = fallback_muted;
          parsed_volume = false;
          continue;
        }
        if (!has_sink) continue;

        std::string trimmed = Trim(line);
        if (trimmed.rfind("Name:", 0) == 0) {
          sink_id = Trim(trimmed.substr(5));
        } else if (trimmed.rfind("Description:", 0) == 0) {
          sink_desc = Trim(trimmed.substr(12));
        } else if (trimmed.rfind("Mute:", 0) == 0) {
          std::string val = Trim(trimmed.substr(5));
          sink_muted = (val.find("yes") != std::string::npos);
        } else if (!parsed_volume && trimmed.rfind("Volume:", 0) == 0) {
          if (ParsePercentage(trimmed, &sink_vol)) {
            parsed_volume = true;
          }
        }
      }
      flush_sink();
    }
  }

  if (fl_value_get_length(list) == 0) {
    std::string route = ClassifyDeviceRoute(default_sink);
    fl_value_append_take(
        list, BuildDeviceMap(default_sink, default_sink, route, true,
                             fallback_volume, fallback_muted));
  }

  return list;
}

FlValue* LinuxAudioDeviceManager::GetCurrentOutputDevice(double fallback_volume,
                                                         bool fallback_muted) {
  g_autoptr(FlValue) devices =
      ListOutputDevices(fallback_volume, fallback_muted);
  size_t count = fl_value_get_length(devices);
  for (size_t i = 0; i < count; ++i) {
    FlValue* dev = fl_value_get_list_value(devices, i);
    FlValue* is_default = fl_value_lookup_string(dev, "isDefault");
    if (is_default && fl_value_get_type(is_default) == FL_VALUE_TYPE_BOOL &&
        fl_value_get_bool(is_default)) {
      return fl_value_ref(dev);
    }
  }
  if (count > 0) {
    return fl_value_ref(fl_value_get_list_value(devices, 0));
  }
  std::string default_sink = ReadDefaultSinkName();
  return BuildDeviceMap(default_sink, default_sink,
                        ClassifyDeviceRoute(default_sink), true,
                        fallback_volume, fallback_muted);
}

bool LinuxAudioDeviceManager::SetOutputDevice(const std::string& device_id) {
  if (device_id.empty()) return false;
  if (LinuxAudioBackendDetector::Detect() != LinuxAudioBackend::kPactl) {
    return false;
  }
  return LinuxCommandRunner::Run({"pactl", "set-default-sink", device_id});
}

}  // namespace xue_hua_navite_volume_controller
