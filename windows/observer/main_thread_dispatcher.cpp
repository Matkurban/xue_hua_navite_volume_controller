#include "observer/main_thread_dispatcher.h"

#include <utility>

namespace xue_hua_navite_volume_controller {

namespace {

constexpr wchar_t kDispatcherWindowClassName[] =
    L"XueHuaVolumeControllerDispatcherWindow";
constexpr UINT kWmDispatchTasks = WM_APP + 101;

}  // namespace

MainThreadDispatcher::MainThreadDispatcher() {
  HINSTANCE instance = GetModuleHandleW(nullptr);
  WNDCLASSEXW window_class{};
  window_class.cbSize = sizeof(WNDCLASSEXW);
  window_class.lpfnWndProc = &MainThreadDispatcher::WindowProc;
  window_class.hInstance = instance;
  window_class.lpszClassName = kDispatcherWindowClassName;
  RegisterClassExW(&window_class);

  hwnd_ = CreateWindowExW(0, kDispatcherWindowClassName, L"", 0, 0, 0, 0, 0,
                          HWND_MESSAGE, nullptr, instance, this);
}

MainThreadDispatcher::~MainThreadDispatcher() { Shutdown(); }

void MainThreadDispatcher::Post(std::function<void()> task) {
  HWND target_hwnd = nullptr;
  {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    if (is_shutting_down_ || !hwnd_) {
      return;
    }
    pending_tasks_.push(std::move(task));
    target_hwnd = hwnd_;
  }
  PostMessageW(target_hwnd, kWmDispatchTasks, 0, 0);
}

void MainThreadDispatcher::Shutdown() {
  HWND hwnd_to_destroy = nullptr;
  {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    is_shutting_down_ = true;
    while (!pending_tasks_.empty()) {
      pending_tasks_.pop();
    }
    hwnd_to_destroy = hwnd_;
    hwnd_ = nullptr;
  }
  if (hwnd_to_destroy) {
    SetWindowLongPtrW(hwnd_to_destroy, GWLP_USERDATA, 0);
    DestroyWindow(hwnd_to_destroy);
  }
}

void MainThreadDispatcher::DrainTasks() {
  std::queue<std::function<void()>> local_tasks;
  {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    if (is_shutting_down_) {
      return;
    }
    std::swap(local_tasks, pending_tasks_);
  }

  while (!local_tasks.empty()) {
    auto task = std::move(local_tasks.front());
    local_tasks.pop();
    if (task) {
      task();
    }
  }
}

LRESULT CALLBACK MainThreadDispatcher::WindowProc(HWND hwnd, UINT message,
                                                  WPARAM wparam,
                                                  LPARAM lparam) {
  if (message == WM_NCCREATE) {
    auto *create_struct = reinterpret_cast<CREATESTRUCTW *>(lparam);
    if (create_struct && create_struct->lpCreateParams) {
      SetWindowLongPtrW(
          hwnd, GWLP_USERDATA,
          reinterpret_cast<LONG_PTR>(create_struct->lpCreateParams));
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
  }

  if (message == kWmDispatchTasks) {
    auto *dispatcher = reinterpret_cast<MainThreadDispatcher *>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (dispatcher) {
      dispatcher->DrainTasks();
    }
    return 0;
  }

  return DefWindowProcW(hwnd, message, wparam, lparam);
}

}  // namespace xue_hua_navite_volume_controller
