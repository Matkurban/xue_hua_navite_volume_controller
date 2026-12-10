#include "com/scoped_com_initializer.h"

#include <objbase.h>

namespace xue_hua_navite_volume_controller {

ScopedComInitializer::ScopedComInitializer() {
  hr_ = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  should_uninitialize_ = (hr_ == S_OK || hr_ == S_FALSE);
}

ScopedComInitializer::~ScopedComInitializer() {
  if (should_uninitialize_) {
    CoUninitialize();
  }
}

}  // namespace xue_hua_navite_volume_controller
