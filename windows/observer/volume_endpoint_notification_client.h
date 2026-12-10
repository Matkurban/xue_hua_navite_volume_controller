#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_OBSERVER_VOLUME_ENDPOINT_NOTIFICATION_CLIENT_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_OBSERVER_VOLUME_ENDPOINT_NOTIFICATION_CLIENT_H_

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>

#include <memory>
#include <mutex>

#include "com/scoped_com_initializer.h"

namespace xue_hua_navite_volume_controller {

class XueHuaNaviteVolumeControllerPlugin;

class VolumeEndpointNotificationClient : public IAudioEndpointVolumeCallback,
                                         public IMMNotificationClient {
 public:
  explicit VolumeEndpointNotificationClient(
      XueHuaNaviteVolumeControllerPlugin *plugin);
  virtual ~VolumeEndpointNotificationClient();

  void Attach();
  void BindDefaultDevice();
  void Detach();

  // IUnknown
  ULONG STDMETHODCALLTYPE AddRef() override;
  ULONG STDMETHODCALLTYPE Release() override;
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid,
                                           VOID **ppvInterface) override;

  // IAudioEndpointVolumeCallback
  HRESULT STDMETHODCALLTYPE
  OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA pNotify) override;

  // IMMNotificationClient
  HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(
      EDataFlow flow, ERole role, LPCWSTR pwstrDeviceId) override;
  HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR pwstrDeviceId) override;
  HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR pwstrDeviceId) override;
  HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR pwstrDeviceId,
                                                 DWORD dwNewState) override;
  HRESULT STDMETHODCALLTYPE
  OnPropertyValueChanged(LPCWSTR pwstrDeviceId,
                         const PROPERTYKEY key) override;

 private:
  void ReleaseComResourcesLocked(IAudioEndpointVolume **out_endpoint_volume,
                                 IMMDevice **out_device,
                                 IMMDeviceEnumerator **out_enumerator);

  LONG ref_count_;
  std::mutex mutex_;
  XueHuaNaviteVolumeControllerPlugin *plugin_;
  IMMDeviceEnumerator *enumerator_;
  IMMDevice *device_;
  IAudioEndpointVolume *endpoint_volume_;
  std::unique_ptr<ScopedComInitializer> com_initializer_;
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_OBSERVER_VOLUME_ENDPOINT_NOTIFICATION_CLIENT_H_
