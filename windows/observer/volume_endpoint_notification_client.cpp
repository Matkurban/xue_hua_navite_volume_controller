#include "observer/volume_endpoint_notification_client.h"

#include "xue_hua_navite_volume_controller_plugin.h"

namespace xue_hua_navite_volume_controller {

VolumeEndpointNotificationClient::VolumeEndpointNotificationClient(
    XueHuaNaviteVolumeControllerPlugin *plugin)
    : ref_count_(1),
      plugin_(plugin),
      enumerator_(nullptr),
      device_(nullptr),
      endpoint_volume_(nullptr) {}

VolumeEndpointNotificationClient::~VolumeEndpointNotificationClient() {
  Detach();
}

void VolumeEndpointNotificationClient::Attach() {
  IAudioEndpointVolume *old_ep = nullptr;
  IMMDevice *old_dev = nullptr;
  IMMDeviceEnumerator *old_enum = nullptr;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    ReleaseComResourcesLocked(&old_ep, &old_dev, &old_enum);
  }
  if (old_ep) {
    old_ep->UnregisterControlChangeNotify(this);
    old_ep->Release();
  }
  if (old_dev) {
    old_dev->Release();
  }
  if (old_enum) {
    old_enum->UnregisterEndpointNotificationCallback(this);
    old_enum->Release();
  }

  std::lock_guard<std::mutex> lock(mutex_);
  if (!plugin_) return;
  if (!com_initializer_) {
    com_initializer_ = std::make_unique<ScopedComInitializer>();
  }

  IMMDeviceEnumerator *new_enum = nullptr;
  HRESULT hr = CoCreateInstance(
      __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&new_enum));
  if (FAILED(hr) || !new_enum) return;

  enumerator_ = new_enum;
  enumerator_->RegisterEndpointNotificationCallback(this);

  IMMDevice *new_device = nullptr;
  hr = enumerator_->GetDefaultAudioEndpoint(eRender, eMultimedia, &new_device);
  if (SUCCEEDED(hr) && new_device) {
    device_ = new_device;
    IAudioEndpointVolume *new_ep = nullptr;
    hr = device_->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                           reinterpret_cast<void **>(&new_ep));
    if (SUCCEEDED(hr) && new_ep) {
      endpoint_volume_ = new_ep;
      endpoint_volume_->RegisterControlChangeNotify(this);
    }
  }
}

void VolumeEndpointNotificationClient::BindDefaultDevice() {
  IAudioEndpointVolume *old_ep = nullptr;
  IMMDevice *old_dev = nullptr;
  IMMDeviceEnumerator *active_enum = nullptr;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!plugin_ || !enumerator_) return;
    old_ep = endpoint_volume_;
    endpoint_volume_ = nullptr;
    old_dev = device_;
    device_ = nullptr;
    active_enum = enumerator_;
    active_enum->AddRef();
  }

  if (old_ep) {
    old_ep->UnregisterControlChangeNotify(this);
    old_ep->Release();
  }
  if (old_dev) {
    old_dev->Release();
  }

  IMMDevice *new_device = nullptr;
  IAudioEndpointVolume *new_ep = nullptr;
  HRESULT hr =
      active_enum->GetDefaultAudioEndpoint(eRender, eMultimedia, &new_device);
  if (SUCCEEDED(hr) && new_device) {
    hr = new_device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL,
                              nullptr, reinterpret_cast<void **>(&new_ep));
    if (SUCCEEDED(hr) && new_ep) {
      new_ep->RegisterControlChangeNotify(this);
    }
  }
  active_enum->Release();

  bool attached = false;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (plugin_ && enumerator_) {
      device_ = new_device;
      endpoint_volume_ = new_ep;
      attached = true;
    }
  }

  if (!attached) {
    if (new_ep) {
      new_ep->UnregisterControlChangeNotify(this);
      new_ep->Release();
    }
    if (new_device) {
      new_device->Release();
    }
  }
}

void VolumeEndpointNotificationClient::Detach() {
  IAudioEndpointVolume *old_ep = nullptr;
  IMMDevice *old_dev = nullptr;
  IMMDeviceEnumerator *old_enum = nullptr;
  std::unique_ptr<ScopedComInitializer> old_com;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    plugin_ = nullptr;
    ReleaseComResourcesLocked(&old_ep, &old_dev, &old_enum);
    old_com = std::move(com_initializer_);
  }

  if (old_ep) {
    old_ep->UnregisterControlChangeNotify(this);
    old_ep->Release();
  }
  if (old_dev) {
    old_dev->Release();
  }
  if (old_enum) {
    old_enum->UnregisterEndpointNotificationCallback(this);
    old_enum->Release();
  }
  old_com.reset();
}

void VolumeEndpointNotificationClient::ReleaseComResourcesLocked(
    IAudioEndpointVolume **out_endpoint_volume, IMMDevice **out_device,
    IMMDeviceEnumerator **out_enumerator) {
  *out_endpoint_volume = endpoint_volume_;
  endpoint_volume_ = nullptr;
  *out_device = device_;
  device_ = nullptr;
  *out_enumerator = enumerator_;
  enumerator_ = nullptr;
}

ULONG STDMETHODCALLTYPE VolumeEndpointNotificationClient::AddRef() {
  return InterlockedIncrement(&ref_count_);
}

ULONG STDMETHODCALLTYPE VolumeEndpointNotificationClient::Release() {
  ULONG ulRef = InterlockedDecrement(&ref_count_);
  if (0 == ulRef) {
    delete this;
  }
  return ulRef;
}

HRESULT STDMETHODCALLTYPE VolumeEndpointNotificationClient::QueryInterface(
    REFIID riid, VOID **ppvInterface) {
  if (IID_IUnknown == riid) {
    AddRef();
    *ppvInterface = static_cast<IUnknown *>(
        static_cast<IAudioEndpointVolumeCallback *>(this));
  } else if (__uuidof(IAudioEndpointVolumeCallback) == riid) {
    AddRef();
    *ppvInterface = static_cast<IAudioEndpointVolumeCallback *>(this);
  } else if (__uuidof(IMMNotificationClient) == riid) {
    AddRef();
    *ppvInterface = static_cast<IMMNotificationClient *>(this);
  } else {
    *ppvInterface = nullptr;
    return E_NOINTERFACE;
  }
  return S_OK;
}

HRESULT STDMETHODCALLTYPE VolumeEndpointNotificationClient::OnNotify(
    PAUDIO_VOLUME_NOTIFICATION_DATA pNotify) {
  if (!pNotify) return S_OK;
  std::lock_guard<std::mutex> lock(mutex_);
  if (plugin_) {
    plugin_->NotifyVolumeChangedFromCallback(pNotify->fMasterVolume,
                                             pNotify->bMuted != FALSE);
  }
  return S_OK;
}

HRESULT STDMETHODCALLTYPE
VolumeEndpointNotificationClient::OnDefaultDeviceChanged(
    EDataFlow flow, ERole role, LPCWSTR /*pwstrDeviceId*/) {
  if (flow != eRender || role != eMultimedia) return S_OK;
  BindDefaultDevice();
  std::lock_guard<std::mutex> lock(mutex_);
  if (plugin_) {
    plugin_->NotifyDefaultDeviceChangedFromCallback();
  }
  return S_OK;
}

HRESULT STDMETHODCALLTYPE
VolumeEndpointNotificationClient::OnDeviceAdded(LPCWSTR) {
  return S_OK;
}

HRESULT STDMETHODCALLTYPE
VolumeEndpointNotificationClient::OnDeviceRemoved(LPCWSTR) {
  return S_OK;
}

HRESULT STDMETHODCALLTYPE
VolumeEndpointNotificationClient::OnDeviceStateChanged(LPCWSTR, DWORD) {
  return S_OK;
}

HRESULT STDMETHODCALLTYPE
VolumeEndpointNotificationClient::OnPropertyValueChanged(LPCWSTR,
                                                         const PROPERTYKEY) {
  return S_OK;
}

}  // namespace xue_hua_navite_volume_controller
