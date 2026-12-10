#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_PLUGIN_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_PLUGIN_H_

#include <flutter/method_channel.h>
#include <flutter/plugin_registrar_windows.h>
#include <flutter/standard_method_codec.h>

#include <memory>
#include <mutex>
#include <string>

#include "audio/windows_audio_device_manager.h"
#include "audio/windows_endpoint_volume_controller.h"
#include "observer/main_thread_dispatcher.h"

namespace xue_hua_navite_volume_controller {

class VolumeEndpointNotificationClient;

class XueHuaNaviteVolumeControllerPlugin : public flutter::Plugin {
 public:
  static void RegisterWithRegistrar(flutter::PluginRegistrarWindows *registrar);

  XueHuaNaviteVolumeControllerPlugin();

  explicit XueHuaNaviteVolumeControllerPlugin(
      std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel);

  virtual ~XueHuaNaviteVolumeControllerPlugin();

  // Disallow copy and assign.
  XueHuaNaviteVolumeControllerPlugin(
      const XueHuaNaviteVolumeControllerPlugin &) = delete;
  XueHuaNaviteVolumeControllerPlugin &operator=(
      const XueHuaNaviteVolumeControllerPlugin &) = delete;

  void HandleMethodCall(
      const flutter::MethodCall<flutter::EncodableValue> &method_call,
      std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

  void NotifyVolumeChangedFromCallback(float new_volume, bool new_muted);
  void NotifyDefaultDeviceChangedFromCallback();

 private:
  void StartEndpointObservation();
  void StopEndpointObservation();
  std::string GetDefaultStreamName();
  void EmitVolumeChange(const flutter::EncodableMap &state_map,
                        double old_volume, const std::string &reason);

  std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel_;
  WindowsEndpointVolumeController volume_controller_;
  WindowsAudioDeviceManager device_manager_;
  MainThreadDispatcher dispatcher_;

  std::mutex mutex_;
  std::string default_stream_name_ = "media";
  bool is_observing_ = false;
  VolumeEndpointNotificationClient *notification_client_ = nullptr;
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_PLUGIN_H_
