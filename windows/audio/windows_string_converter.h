#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_AUDIO_WINDOWS_STRING_CONVERTER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_AUDIO_WINDOWS_STRING_CONVERTER_H_

#include <string>

namespace xue_hua_navite_volume_controller {

class WindowsStringConverter {
 public:
  static std::string WideToUtf8(const std::wstring &wstr);
  static std::wstring Utf8ToWide(const std::string &str);
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_AUDIO_WINDOWS_STRING_CONVERTER_H_
