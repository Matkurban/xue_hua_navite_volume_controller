#include "audio/windows_audio_device_manager.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <endpointvolume.h>
#include <functiondiscoverykeys_devpkey.h>
#include <mmdeviceapi.h>
#include <propidl.h>

#include <algorithm>
#include <cctype>
#include <string>

#include "audio/windows_string_converter.h"
#include "com/policy_config_client.h"
#include "com/policy_config_interface.h"
#include "com/scoped_com_initializer.h"

namespace xue_hua_navite_volume_controller {

std::string WindowsAudioDeviceManager::ClassifyDeviceRoute(
    const std::string &name) {
  std::string lower = name;
  std::transform(lower.begin(), lower.end(), lower.begin(),
                 [](unsigned char c) {
                   return static_cast<char>(std::tolower(c));
                 });
  if (lower.find("bluetooth") != std::string::npos ||
      lower.find("airpods") != std::string::npos) {
    return "bluetooth";
  }
  if (lower.find("usb") != std::string::npos) {
    return "usb";
  }
  if (lower.find("hdmi") != std::string::npos ||
      lower.find("displayport") != std::string::npos ||
      lower.find("nvidia") != std::string::npos) {
    return "hdmi";
  }
  if (lower.find("headphone") != std::string::npos ||
      lower.find("headset") != std::string::npos) {
    return "wiredHeadset";
  }
  return "speaker";
}

flutter::EncodableList WindowsAudioDeviceManager::ListOutputDevices() {
  ScopedComInitializer com;
  flutter::EncodableList list;
  IMMDeviceEnumerator *enumerator = nullptr;
  IMMDeviceCollection *collection = nullptr;
  IMMDevice *default_device = nullptr;
  std::wstring default_id;

  HRESULT hr = CoCreateInstance(
      __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&enumerator));
  if (FAILED(hr) || !enumerator) return list;

  if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia,
                                                    &default_device)) &&
      default_device) {
    LPWSTR raw_id = nullptr;
    if (SUCCEEDED(default_device->GetId(&raw_id)) && raw_id) {
      default_id = raw_id;
      CoTaskMemFree(raw_id);
    }
    default_device->Release();
  }

  if (SUCCEEDED(enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE,
                                               &collection)) &&
      collection) {
    UINT count = 0;
    collection->GetCount(&count);
    for (UINT i = 0; i < count; ++i) {
      IMMDevice *dev = nullptr;
      if (SUCCEEDED(collection->Item(i, &dev)) && dev) {
        std::wstring dev_id;
        LPWSTR raw_id = nullptr;
        if (SUCCEEDED(dev->GetId(&raw_id)) && raw_id) {
          dev_id = raw_id;
          CoTaskMemFree(raw_id);
        }

        std::string friendly_name = "Windows Audio Output";
        IPropertyStore *props = nullptr;
        if (SUCCEEDED(dev->OpenPropertyStore(STGM_READ, &props)) && props) {
          PROPVARIANT var_name;
          PropVariantInit(&var_name);
          if (SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &var_name)) &&
              var_name.vt == VT_LPWSTR && var_name.pwszVal) {
            friendly_name =
                WindowsStringConverter::WideToUtf8(var_name.pwszVal);
          }
          PropVariantClear(&var_name);
          props->Release();
        }

        float dev_vol = 0.5f;
        BOOL dev_muted = FALSE;
        IAudioEndpointVolume *ep_vol = nullptr;
        if (SUCCEEDED(dev->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL,
                                    nullptr,
                                    reinterpret_cast<void **>(&ep_vol))) &&
            ep_vol) {
          ep_vol->GetMasterVolumeLevelScalar(&dev_vol);
          ep_vol->GetMute(&dev_muted);
          ep_vol->Release();
        }

        flutter::EncodableMap dev_map;
        dev_map[flutter::EncodableValue("id")] =
            flutter::EncodableValue(WindowsStringConverter::WideToUtf8(dev_id));
        dev_map[flutter::EncodableValue("name")] =
            flutter::EncodableValue(friendly_name);
        dev_map[flutter::EncodableValue("route")] =
            flutter::EncodableValue(ClassifyDeviceRoute(friendly_name));
        dev_map[flutter::EncodableValue("isDefault")] =
            flutter::EncodableValue(dev_id == default_id);
        dev_map[flutter::EncodableValue("isOutput")] =
            flutter::EncodableValue(true);
        dev_map[flutter::EncodableValue("isInput")] =
            flutter::EncodableValue(false);
        dev_map[flutter::EncodableValue("volume")] =
            flutter::EncodableValue(static_cast<double>(dev_vol));
        dev_map[flutter::EncodableValue("isMuted")] =
            flutter::EncodableValue(dev_muted != FALSE);

        list.push_back(flutter::EncodableValue(dev_map));
        dev->Release();
      }
    }
    collection->Release();
  }
  enumerator->Release();
  return list;
}

bool WindowsAudioDeviceManager::SelectDefaultOutputDevice(
    const std::string &device_id) {
  if (device_id.empty()) return false;
  ScopedComInitializer com;
  std::wstring wide_id = WindowsStringConverter::Utf8ToWide(device_id);
  IPolicyConfig *policy_config = nullptr;
  HRESULT hr = CoCreateInstance(
      __uuidof(CPolicyConfigClient), nullptr, CLSCTX_ALL,
      __uuidof(IPolicyConfig), reinterpret_cast<void **>(&policy_config));
  if (SUCCEEDED(hr) && policy_config) {
    HRESULT r1 = policy_config->SetDefaultEndpoint(wide_id.c_str(), eConsole);
    HRESULT r2 =
        policy_config->SetDefaultEndpoint(wide_id.c_str(), eMultimedia);
    HRESULT r3 =
        policy_config->SetDefaultEndpoint(wide_id.c_str(), eCommunications);
    policy_config->Release();
    return SUCCEEDED(r1) || SUCCEEDED(r2) || SUCCEEDED(r3);
  }
  return false;
}

}  // namespace xue_hua_navite_volume_controller
