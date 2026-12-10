#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_OBSERVER_MAIN_THREAD_DISPATCHER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_OBSERVER_MAIN_THREAD_DISPATCHER_H_

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <functional>
#include <mutex>
#include <queue>

namespace xue_hua_navite_volume_controller {

class MainThreadDispatcher {
 public:
  MainThreadDispatcher();
  ~MainThreadDispatcher();

  MainThreadDispatcher(const MainThreadDispatcher &) = delete;
  MainThreadDispatcher &operator=(const MainThreadDispatcher &) = delete;

  void Post(std::function<void()> task);
  void Shutdown();

 private:
  static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wparam,
                                     LPARAM lparam);
  void DrainTasks();

  HWND hwnd_ = nullptr;
  std::mutex queue_mutex_;
  std::queue<std::function<void()>> pending_tasks_;
  bool is_shutting_down_ = false;
};

}  // namespace xue_hua_navite_volume_controller

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_VOLUME_CONTROLLER_OBSERVER_MAIN_THREAD_DISPATCHER_H_
