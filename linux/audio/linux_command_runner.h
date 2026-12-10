#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_COMMAND_RUNNER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_COMMAND_RUNNER_H_

#include <string>
#include <vector>

namespace xue_hua_navite_volume_controller {

class LinuxCommandRunner {
 public:
  static bool CommandExists(const char* binary);
  static bool Run(const std::vector<std::string>& args,
                  std::string* stdout_output = nullptr);
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_LINUX_COMMAND_RUNNER_H_
