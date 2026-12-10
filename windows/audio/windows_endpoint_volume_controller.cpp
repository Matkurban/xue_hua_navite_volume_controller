#include "audio/windows_endpoint_volume_controller.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <audioclient.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <functiondiscoverykeys_devpkey.h>
#include <mmdeviceapi.h>
#include <propidl.h>

#include <algorithm>
#include <string>

#include "audio/windows_audio_device_manager.h"
#include "audio/windows_string_converter.h"
#include "com/scoped_com_initializer.h"

namespace xue_hua_navite_volume_controller {

double WindowsEndpointVolumeController::ReadMasterVolume() {
  ScopedComInitializer com;
  IMMDeviceEnumerator *enumerator = nullptr;
  IMMDevice *device = nullptr;
  IAudioEndpointVolume *endpoint_volume = nullptr;
  float level = 0.5f;

  HRESULT hr = CoCreateInstance(
      __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&enumerator));
  if (SUCCEEDED(hr) && enumerator) {
    hr = enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &device);
    if (SUCCEEDED(hr) && device) {
      hr = device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                            reinterpret_cast<void **>(&endpoint_volume));
      if (SUCCEEDED(hr) && endpoint_volume) {
        endpoint_volume->GetMasterVolumeLevelScalar(&level);
        endpoint_volume->Release();
      }
      device->Release();
    }
    enumerator->Release();
  }
  return std::clamp(static_cast<double>(level), 0.0, 1.0);
}

bool WindowsEndpointVolumeController::ReadMasterMuted() {
  ScopedComInitializer com;
  IMMDeviceEnumerator *enumerator = nullptr;
  IMMDevice *device = nullptr;
  IAudioEndpointVolume *endpoint_volume = nullptr;
  BOOL muted = FALSE;

  HRESULT hr = CoCreateInstance(
      __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&enumerator));
  if (SUCCEEDED(hr) && enumerator) {
    hr = enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &device);
    if (SUCCEEDED(hr) && device) {
      hr = device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                            reinterpret_cast<void **>(&endpoint_volume));
      if (SUCCEEDED(hr) && endpoint_volume) {
        endpoint_volume->GetMute(&muted);
        endpoint_volume->Release();
      }
      device->Release();
    }
    enumerator->Release();
  }
  return muted != FALSE || ReadMasterVolume() <= 0.0001;
}

flutter::EncodableMap WindowsEndpointVolumeController::BuildVolumeStateMap(
    const std::string &stream_name) {
  ScopedComInitializer com;
  float vol_scalar = 0.5f;
  float vol_db = 0.0f;
  BOOL muted = FALSE;
  UINT current_step = 50;
  UINT step_count = 100;
  std::string device_name = "Windows Default Speaker";
  std::string device_id = "default";

  IMMDeviceEnumerator *enumerator = nullptr;
  IMMDevice *device = nullptr;
  IAudioEndpointVolume *endpoint_volume = nullptr;

  HRESULT hr = CoCreateInstance(
      __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&enumerator));
  if (SUCCEEDED(hr) && enumerator) {
    hr = enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &device);
    if (SUCCEEDED(hr) && device) {
      LPWSTR raw_id = nullptr;
      if (SUCCEEDED(device->GetId(&raw_id)) && raw_id) {
        device_id = WindowsStringConverter::WideToUtf8(raw_id);
        CoTaskMemFree(raw_id);
      }

      IPropertyStore *props = nullptr;
      if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, &props)) && props) {
        PROPVARIANT var_name;
        PropVariantInit(&var_name);
        if (SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &var_name)) &&
            var_name.vt == VT_LPWSTR && var_name.pwszVal) {
          device_name = WindowsStringConverter::WideToUtf8(var_name.pwszVal);
        }
        PropVariantClear(&var_name);
        props->Release();
      }

      hr = device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                            reinterpret_cast<void **>(&endpoint_volume));
      if (SUCCEEDED(hr) && endpoint_volume) {
        endpoint_volume->GetMasterVolumeLevelScalar(&vol_scalar);
        endpoint_volume->GetMasterVolumeLevel(&vol_db);
        endpoint_volume->GetMute(&muted);
        endpoint_volume->GetVolumeStepInfo(&current_step, &step_count);
        endpoint_volume->Release();
      }
      device->Release();
    }
    enumerator->Release();
  }

  double normalized = std::clamp(static_cast<double>(vol_scalar), 0.0, 1.0);
  bool is_muted = (muted != FALSE) || (normalized <= 0.0001);
  {
    std::lock_guard<std::mutex> lock(state_mutex_);
    last_known_volume_ = normalized;
    if (!is_muted && normalized > 0.0001) {
      pre_mute_volume_ = normalized;
    }
  }

  flutter::EncodableMap map;
  map[flutter::EncodableValue("volume")] = flutter::EncodableValue(normalized);
  map[flutter::EncodableValue("isMuted")] = flutter::EncodableValue(is_muted);
  map[flutter::EncodableValue("streamType")] =
      flutter::EncodableValue(stream_name);
  map[flutter::EncodableValue("stepIndex")] =
      flutter::EncodableValue(static_cast<int32_t>(current_step));
  map[flutter::EncodableValue("maxSteps")] = flutter::EncodableValue(
      static_cast<int32_t>(step_count > 0 ? step_count : 100));
  map[flutter::EncodableValue("minSteps")] = flutter::EncodableValue(0);
  map[flutter::EncodableValue("volumeDb")] =
      flutter::EncodableValue(static_cast<double>(vol_db));
  map[flutter::EncodableValue("ringerMode")] = flutter::EncodableValue(
      is_muted ? std::string("silent") : std::string("normal"));
  map[flutter::EncodableValue("outputDeviceName")] =
      flutter::EncodableValue(device_name);
  map[flutter::EncodableValue("outputRoute")] = flutter::EncodableValue(
      WindowsAudioDeviceManager::ClassifyDeviceRoute(device_name));
  map[flutter::EncodableValue("outputDeviceId")] =
      flutter::EncodableValue(device_id);
  return map;
}

flutter::EncodableMap WindowsEndpointVolumeController::WriteMasterVolume(
    double target_volume, const std::string &stream_name,
    double *out_old_volume) {
  ScopedComInitializer com;
  double clamped = std::clamp(target_volume, 0.0, 1.0);
  double old_vol = ReadMasterVolume();
  if (out_old_volume) {
    *out_old_volume = old_vol;
  }

  IMMDeviceEnumerator *enumerator = nullptr;
  IMMDevice *device = nullptr;
  IAudioEndpointVolume *endpoint_volume = nullptr;

  HRESULT hr = CoCreateInstance(
      __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&enumerator));
  if (SUCCEEDED(hr) && enumerator) {
    hr = enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &device);
    if (SUCCEEDED(hr) && device) {
      hr = device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                            reinterpret_cast<void **>(&endpoint_volume));
      if (SUCCEEDED(hr) && endpoint_volume) {
        endpoint_volume->SetMasterVolumeLevelScalar(
            static_cast<float>(clamped), nullptr);
        if (clamped > 0.0001) {
          {
            std::lock_guard<std::mutex> lock(state_mutex_);
            pre_mute_volume_ = clamped;
          }
          endpoint_volume->SetMute(FALSE, nullptr);
        }
        endpoint_volume->Release();
      }
      device->Release();
    }
    enumerator->Release();
  }

  return BuildVolumeStateMap(stream_name);
}

flutter::EncodableMap WindowsEndpointVolumeController::WriteMasterMuted(
    bool muted, const std::string &stream_name, double *out_old_volume) {
  ScopedComInitializer com;
  double old_vol = ReadMasterVolume();
  if (out_old_volume) {
    *out_old_volume = old_vol;
  }
  double restore_vol = 0.5;
  {
    std::lock_guard<std::mutex> lock(state_mutex_);
    if (muted && old_vol > 0.0001) {
      pre_mute_volume_ = old_vol;
    }
    restore_vol = pre_mute_volume_ > 0.0001 ? pre_mute_volume_ : 0.5;
  }

  IMMDeviceEnumerator *enumerator = nullptr;
  IMMDevice *device = nullptr;
  IAudioEndpointVolume *endpoint_volume = nullptr;

  HRESULT hr = CoCreateInstance(
      __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&enumerator));
  if (SUCCEEDED(hr) && enumerator) {
    hr = enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &device);
    if (SUCCEEDED(hr) && device) {
      hr = device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                            reinterpret_cast<void **>(&endpoint_volume));
      if (SUCCEEDED(hr) && endpoint_volume) {
        endpoint_volume->SetMute(muted ? TRUE : FALSE, nullptr);
        if (!muted && old_vol <= 0.0001) {
          endpoint_volume->SetMasterVolumeLevelScalar(
              static_cast<float>(restore_vol), nullptr);
        }
        endpoint_volume->Release();
      }
      device->Release();
    }
    enumerator->Release();
  }

  return BuildVolumeStateMap(stream_name);
}

double WindowsEndpointVolumeController::ReadProcessAppVolume() {
  ScopedComInitializer com;
  IMMDeviceEnumerator *enumerator = nullptr;
  IMMDevice *device = nullptr;
  IAudioSessionManager *session_manager = nullptr;
  ISimpleAudioVolume *simple_volume = nullptr;
  float level = 1.0f;

  HRESULT hr = CoCreateInstance(
      __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&enumerator));
  if (SUCCEEDED(hr) && enumerator) {
    hr = enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &device);
    if (SUCCEEDED(hr) && device) {
      hr = device->Activate(__uuidof(IAudioSessionManager), CLSCTX_ALL, nullptr,
                            reinterpret_cast<void **>(&session_manager));
      if (SUCCEEDED(hr) && session_manager) {
        hr = session_manager->GetSimpleAudioVolume(nullptr, FALSE,
                                                   &simple_volume);
        if (SUCCEEDED(hr) && simple_volume) {
          simple_volume->GetMasterVolume(&level);
          simple_volume->Release();
        }
        session_manager->Release();
      }
      device->Release();
    }
    enumerator->Release();
  }
  return std::clamp(static_cast<double>(level), 0.0, 1.0);
}

double WindowsEndpointVolumeController::WriteProcessAppVolume(
    double target_volume) {
  ScopedComInitializer com;
  double clamped = std::clamp(target_volume, 0.0, 1.0);
  IMMDeviceEnumerator *enumerator = nullptr;
  IMMDevice *device = nullptr;
  IAudioSessionManager *session_manager = nullptr;
  ISimpleAudioVolume *simple_volume = nullptr;

  HRESULT hr = CoCreateInstance(
      __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&enumerator));
  if (SUCCEEDED(hr) && enumerator) {
    hr = enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &device);
    if (SUCCEEDED(hr) && device) {
      hr = device->Activate(__uuidof(IAudioSessionManager), CLSCTX_ALL, nullptr,
                            reinterpret_cast<void **>(&session_manager));
      if (SUCCEEDED(hr) && session_manager) {
        hr = session_manager->GetSimpleAudioVolume(nullptr, FALSE,
                                                   &simple_volume);
        if (SUCCEEDED(hr) && simple_volume) {
          simple_volume->SetMasterVolume(static_cast<float>(clamped), nullptr);
          simple_volume->Release();
        }
        session_manager->Release();
      }
      device->Release();
    }
    enumerator->Release();
  }
  return ReadProcessAppVolume();
}

double WindowsEndpointVolumeController::GetLastKnownVolume() {
  std::lock_guard<std::mutex> lock(state_mutex_);
  return last_known_volume_;
}

void WindowsEndpointVolumeController::SetLastKnownVolume(double volume) {
  std::lock_guard<std::mutex> lock(state_mutex_);
  last_known_volume_ = std::clamp(volume, 0.0, 1.0);
}

}  // namespace xue_hua_navite_volume_controller
