#include "audio/windows_string_converter.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace xue_hua_navite_volume_controller {

std::string WindowsStringConverter::WideToUtf8(const std::wstring &wstr) {
  if (wstr.empty()) return std::string();
  int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(),
                                        static_cast<int>(wstr.size()), nullptr,
                                        0, nullptr, nullptr);
  if (size_needed <= 0) return std::string();
  std::string result(size_needed, 0);
  WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), static_cast<int>(wstr.size()),
                      &result[0], size_needed, nullptr, nullptr);
  return result;
}

std::wstring WindowsStringConverter::Utf8ToWide(const std::string &str) {
  if (str.empty()) return std::wstring();
  int size_needed = MultiByteToWideChar(CP_UTF8, 0, str.c_str(),
                                        static_cast<int>(str.size()), nullptr,
                                        0);
  if (size_needed <= 0) return std::wstring();
  std::wstring result(size_needed, 0);
  MultiByteToWideChar(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()),
                      &result[0], size_needed);
  return result;
}

}  // namespace xue_hua_navite_volume_controller
