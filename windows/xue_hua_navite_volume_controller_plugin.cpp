#include "xue_hua_navite_volume_controller_plugin.h"

#include <flutter/method_channel.h>
#include <flutter/plugin_registrar_windows.h>
#include <flutter/standard_method_codec.h>

#include <algorithm>
#include <chrono>
#include <memory>
#include <string>

#include "model/windows_capabilities_provider.h"
#include "observer/volume_endpoint_notification_client.h"

namespace xue_hua_navite_volume_controller {

// static
void XueHuaNaviteVolumeControllerPlugin::RegisterWithRegistrar(
    flutter::PluginRegistrarWindows *registrar) {
  auto channel =
      std::make_unique<flutter::MethodChannel<flutter::EncodableValue>>(
          registrar->messenger(), "xue_hua_navite_volume_controller",
          &flutter::StandardMethodCodec::GetInstance());

  auto *channel_raw = channel.get();
  auto plugin = std::make_unique<XueHuaNaviteVolumeControllerPlugin>(
      std::move(channel));

  channel_raw->SetMethodCallHandler(
      [plugin_pointer = plugin.get()](const auto &call, auto result) {
        plugin_pointer->HandleMethodCall(call, std::move(result));
      });

  registrar->AddPlugin(std::move(plugin));
}

XueHuaNaviteVolumeControllerPlugin::XueHuaNaviteVolumeControllerPlugin()
    : channel_(nullptr) {}

XueHuaNaviteVolumeControllerPlugin::XueHuaNaviteVolumeControllerPlugin(
    std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel)
    : channel_(std::move(channel)) {}

XueHuaNaviteVolumeControllerPlugin::~XueHuaNaviteVolumeControllerPlugin() {
  StopEndpointObservation();
  dispatcher_.Shutdown();
}

std::string XueHuaNaviteVolumeControllerPlugin::GetDefaultStreamName() {
  std::lock_guard<std::mutex> lock(mutex_);
  return default_stream_name_;
}

void XueHuaNaviteVolumeControllerPlugin::HandleMethodCall(
    const flutter::MethodCall<flutter::EncodableValue> &method_call,
    std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result) {
  const std::string &method = method_call.method_name();
  const auto *args = std::get_if<flutter::EncodableMap>(method_call.arguments());

  auto get_string_arg = [&](const std::string &key,
                            const std::string &fallback) -> std::string {
    if (!args) return fallback;
    auto it = args->find(flutter::EncodableValue(key));
    if (it != args->end()) {
      if (const auto *val = std::get_if<std::string>(&it->second)) {
        return *val;
      }
    }
    return fallback;
  };

  auto get_double_arg = [&](const std::string &key, double fallback) -> double {
    if (!args) return fallback;
    auto it = args->find(flutter::EncodableValue(key));
    if (it != args->end()) {
      if (const auto *val = std::get_if<double>(&it->second)) return *val;
      if (const auto *ival = std::get_if<int32_t>(&it->second)) {
        return static_cast<double>(*ival);
      }
      if (const auto *lval = std::get_if<int64_t>(&it->second)) {
        return static_cast<double>(*lval);
      }
    }
    return fallback;
  };

  auto get_bool_arg = [&](const std::string &key, bool fallback) -> bool {
    if (!args) return fallback;
    auto it = args->find(flutter::EncodableValue(key));
    if (it != args->end()) {
      if (const auto *val = std::get_if<bool>(&it->second)) return *val;
    }
    return fallback;
  };

  if (method == "initialize") {
    std::string stream = get_string_arg("defaultStream", "media");
    {
      std::lock_guard<std::mutex> lock(mutex_);
      default_stream_name_ = stream;
    }
    bool listen = get_bool_arg("listenToVolumeChanges", true);
    if (listen) {
      StartEndpointObservation();
    } else {
      StopEndpointObservation();
    }
    result->Success(
        flutter::EncodableValue(volume_controller_.BuildVolumeStateMap(stream)));
  } else if (method == "getCapabilities") {
    result->Success(flutter::EncodableValue(
        WindowsCapabilitiesProvider::BuildCapabilitiesMap()));
  } else if (method == "getVolumeState") {
    std::string stream = get_string_arg("streamType", GetDefaultStreamName());
    result->Success(
        flutter::EncodableValue(volume_controller_.BuildVolumeStateMap(stream)));
  } else if (method == "getVolume") {
    result->Success(
        flutter::EncodableValue(volume_controller_.ReadMasterVolume()));
  } else if (method == "setVolume") {
    std::string stream = get_string_arg("streamType", GetDefaultStreamName());
    double vol = std::clamp(get_double_arg("volume", 0.5), 0.0, 1.0);
    double old_vol = 0.0;
    auto state = volume_controller_.WriteMasterVolume(vol, stream, &old_vol);
    EmitVolumeChange(state, old_vol, "programmatic");
    result->Success(flutter::EncodableValue(state));
  } else if (method == "adjustVolume") {
    std::string stream = get_string_arg("streamType", GetDefaultStreamName());
    double delta = std::clamp(get_double_arg("delta", 0.0), -1.0, 1.0);
    double target =
        std::clamp(volume_controller_.ReadMasterVolume() + delta, 0.0, 1.0);
    double old_vol = 0.0;
    auto state = volume_controller_.WriteMasterVolume(target, stream, &old_vol);
    EmitVolumeChange(state, old_vol, "adjustVolume");
    result->Success(flutter::EncodableValue(state));
  } else if (method == "stepVolume") {
    std::string stream = get_string_arg("streamType", GetDefaultStreamName());
    std::string direction = get_string_arg("direction", "up");
    double old_vol = 0.0;
    if (direction == "mute") {
      auto state = volume_controller_.WriteMasterMuted(
          !volume_controller_.ReadMasterMuted(), stream, &old_vol);
      EmitVolumeChange(state, old_vol, "muteChange");
      result->Success(flutter::EncodableValue(state));
    } else {
      double delta = (direction == "up") ? 0.02 : -0.02;
      double target =
          std::clamp(volume_controller_.ReadMasterVolume() + delta, 0.0, 1.0);
      auto state =
          volume_controller_.WriteMasterVolume(target, stream, &old_vol);
      EmitVolumeChange(state, old_vol, "stepVolume");
      result->Success(flutter::EncodableValue(state));
    }
  } else if (method == "getAllStreamVolumes") {
    flutter::EncodableMap map;
    map[flutter::EncodableValue("media")] =
        flutter::EncodableValue(volume_controller_.ReadMasterVolume());
    result->Success(flutter::EncodableValue(map));
  } else if (method == "isMuted") {
    result->Success(
        flutter::EncodableValue(volume_controller_.ReadMasterMuted()));
  } else if (method == "setMute") {
    std::string stream = get_string_arg("streamType", GetDefaultStreamName());
    bool muted = get_bool_arg("muted", false);
    double old_vol = 0.0;
    auto state = volume_controller_.WriteMasterMuted(muted, stream, &old_vol);
    EmitVolumeChange(state, old_vol, "muteChange");
    result->Success(flutter::EncodableValue(state));
  } else if (method == "toggleMute") {
    std::string stream = get_string_arg("streamType", GetDefaultStreamName());
    double old_vol = 0.0;
    auto state = volume_controller_.WriteMasterMuted(
        !volume_controller_.ReadMasterMuted(), stream, &old_vol);
    EmitVolumeChange(state, old_vol, "muteChange");
    result->Success(flutter::EncodableValue(state));
  } else if (method == "getRingerMode") {
    result->Success(flutter::EncodableValue(
        volume_controller_.ReadMasterMuted() ? std::string("silent")
                                             : std::string("normal")));
  } else if (method == "setRingerMode") {
    std::string mode = get_string_arg("ringerMode", "normal");
    bool should_mute = (mode == "silent" || mode == "vibrate");
    double old_vol = 0.0;
    auto state = volume_controller_.WriteMasterMuted(
        should_mute, GetDefaultStreamName(), &old_vol);
    EmitVolumeChange(state, old_vol, "muteChange");
    result->Success(flutter::EncodableValue(
        should_mute ? std::string("silent") : std::string("normal")));
  } else if (method == "hasDoNotDisturbAccess" ||
             method == "requestDoNotDisturbAccess") {
    result->Success(flutter::EncodableValue(true));
  } else if (method == "setShowSystemUI" ||
             method == "setInterceptHardwareButtons") {
    result->Success();
  } else if (method == "getOutputDevices") {
    result->Success(
        flutter::EncodableValue(device_manager_.ListOutputDevices()));
  } else if (method == "getCurrentOutputDevice") {
    auto devices = device_manager_.ListOutputDevices();
    for (const auto &val : devices) {
      if (const auto *map = std::get_if<flutter::EncodableMap>(&val)) {
        auto it = map->find(flutter::EncodableValue("isDefault"));
        if (it != map->end() && std::get_if<bool>(&it->second) &&
            *std::get_if<bool>(&it->second)) {
          result->Success(val);
          return;
        }
      }
    }
    if (!devices.empty()) {
      result->Success(devices.front());
    } else {
      result->Success();
    }
  } else if (method == "setOutputDevice") {
    std::string device_id = get_string_arg("deviceId", "");
    result->Success(flutter::EncodableValue(
        device_manager_.SelectDefaultOutputDevice(device_id)));
  } else if (method == "getAppVolume") {
    result->Success(
        flutter::EncodableValue(volume_controller_.ReadProcessAppVolume()));
  } else if (method == "setAppVolume") {
    double vol = std::clamp(get_double_arg("volume", 1.0), 0.0, 1.0);
    result->Success(
        flutter::EncodableValue(volume_controller_.WriteProcessAppVolume(vol)));
  } else if (method == "dispose") {
    StopEndpointObservation();
    result->Success();
  } else {
    result->NotImplemented();
  }
}

void XueHuaNaviteVolumeControllerPlugin::StartEndpointObservation() {
  VolumeEndpointNotificationClient *client_to_attach = nullptr;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (is_observing_) return;
    is_observing_ = true;
    notification_client_ = new VolumeEndpointNotificationClient(this);
    client_to_attach = notification_client_;
    client_to_attach->AddRef();
  }
  client_to_attach->Attach();
  client_to_attach->Release();
}

void XueHuaNaviteVolumeControllerPlugin::StopEndpointObservation() {
  VolumeEndpointNotificationClient *client_to_release = nullptr;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!is_observing_) return;
    is_observing_ = false;
    client_to_release = notification_client_;
    notification_client_ = nullptr;
  }
  if (client_to_release) {
    client_to_release->Detach();
    client_to_release->Release();
  }
}

void XueHuaNaviteVolumeControllerPlugin::NotifyVolumeChangedFromCallback(
    float new_volume, bool /*new_muted*/) {
  double clamped = std::clamp(static_cast<double>(new_volume), 0.0, 1.0);
  dispatcher_.Post([this, clamped]() {
    double prev_vol = volume_controller_.GetLastKnownVolume();
    volume_controller_.SetLastKnownVolume(clamped);
    auto state = volume_controller_.BuildVolumeStateMap(GetDefaultStreamName());
    EmitVolumeChange(state, prev_vol, "system");
  });
}

void XueHuaNaviteVolumeControllerPlugin::
    NotifyDefaultDeviceChangedFromCallback() {
  dispatcher_.Post([this]() {
    double prev_vol = volume_controller_.GetLastKnownVolume();
    auto state = volume_controller_.BuildVolumeStateMap(GetDefaultStreamName());
    EmitVolumeChange(state, prev_vol, "routeChange");
  });
}

void XueHuaNaviteVolumeControllerPlugin::EmitVolumeChange(
    const flutter::EncodableMap &state_map, double old_volume,
    const std::string &reason) {
  if (!channel_) return;
  auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch())
                    .count();
  flutter::EncodableMap event;
  event[flutter::EncodableValue("state")] = flutter::EncodableValue(state_map);
  event[flutter::EncodableValue("oldVolume")] =
      flutter::EncodableValue(old_volume);
  event[flutter::EncodableValue("reason")] = flutter::EncodableValue(reason);
  event[flutter::EncodableValue("timestamp")] =
      flutter::EncodableValue(static_cast<int64_t>(now_ms));

  channel_->InvokeMethod("onVolumeChanged",
                         std::make_unique<flutter::EncodableValue>(event));
}

}  // namespace xue_hua_navite_volume_controller
