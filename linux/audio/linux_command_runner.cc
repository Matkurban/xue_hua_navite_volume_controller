#include "audio/linux_command_runner.h"

#include <glib.h>
#include <sys/wait.h>

#include <vector>

namespace xue_hua_navite_volume_controller {

bool LinuxCommandRunner::CommandExists(const char* binary) {
  if (!binary || binary[0] == '\0') return false;
  gchar* path = g_find_program_in_path(binary);
  if (path != nullptr) {
    g_free(path);
    return true;
  }
  return false;
}

bool LinuxCommandRunner::Run(const std::vector<std::string>& args,
                             std::string* stdout_output) {
  if (args.empty()) return false;

  std::vector<gchar*> argv;
  argv.reserve(args.size() + 1);
  for (const auto& arg : args) {
    argv.push_back(const_cast<gchar*>(arg.c_str()));
  }
  argv.push_back(nullptr);

  gchar** envp = g_get_environ();
  envp = g_environ_setenv(envp, "LC_ALL", "C", TRUE);

  gchar* standard_output = nullptr;
  gint wait_status = 0;
  GError* error = nullptr;

  gboolean spawned = g_spawn_sync(
      nullptr, argv.data(), envp,
      static_cast<GSpawnFlags>(G_SPAWN_SEARCH_PATH |
                               G_SPAWN_STDERR_TO_DEV_NULL),
      nullptr, nullptr, stdout_output ? &standard_output : nullptr, nullptr,
      &wait_status, &error);

  g_strfreev(envp);

  if (error != nullptr) {
    g_error_free(error);
  }

  if (stdout_output != nullptr) {
    if (standard_output != nullptr) {
      *stdout_output = standard_output;
    } else {
      stdout_output->clear();
    }
  }
  if (standard_output != nullptr) {
    g_free(standard_output);
  }

  if (!spawned) {
    return false;
  }
  return WIFEXITED(wait_status) && WEXITSTATUS(wait_status) == 0;
}

}  // namespace xue_hua_navite_volume_controller
