#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_COM_SCOPED_COM_INITIALIZER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_COM_SCOPED_COM_INITIALIZER_H_

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace xue_hua_navite_volume_controller {

class ScopedComInitializer {
 public:
  ScopedComInitializer();
  ~ScopedComInitializer();

  ScopedComInitializer(const ScopedComInitializer &) = delete;
  ScopedComInitializer &operator=(const ScopedComInitializer &) = delete;

 private:
  HRESULT hr_;
  bool should_uninitialize_;
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_COM_SCOPED_COM_INITIALIZER_H_
