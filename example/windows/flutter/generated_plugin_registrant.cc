//
//  Generated file. Do not edit.
//

// clang-format off

#include "generated_plugin_registrant.h"

#include <xue_hua_file_operations/xue_hua_file_operations_plugin_c_api.h>
#include <xue_hua_navite_volume_controller/xue_hua_navite_volume_controller_plugin_c_api.h>

void RegisterPlugins(flutter::PluginRegistry* registry) {
  XueHuaFileOperationsPluginCApiRegisterWithRegistrar(
      registry->GetRegistrarForPlugin("XueHuaFileOperationsPluginCApi"));
  XueHuaNaviteVolumeControllerPluginCApiRegisterWithRegistrar(
      registry->GetRegistrarForPlugin("XueHuaNaviteVolumeControllerPluginCApi"));
}
