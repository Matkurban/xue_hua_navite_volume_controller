## 1.1.0

* **Bug Fixes**:
  * **Web**: Fixed `setWebGainBoost(1.0)` not resetting previously bound `GainNode` elements back to `1.0`; fixed `dispose()` to remove DOM `volumechange` listeners, clear `_gainNodes`, close `_audioContext`, and reset `_initialized`.
  * **Android**: Fixed `initialize(listenToVolumeChanges: false)` not stopping active observers; tracked mute state changes alongside volume values; added `isAttached` guard and `mainHandler.removeCallbacksAndMessages(null)` on engine detach; safely restored `Window.Callback` only when still owned by this plugin.
  * **iOS**: Used `AVAudioSession.sharedInstance().outputVolume` as the authoritative volume source and executed main-thread slider updates synchronously; dispatched KVO callbacks to `DispatchQueue.main.async` to prevent data races; stopped observers when `listenToVolumeChanges` is `false`.
  * **macOS**: Fixed `CFString` memory leak in `readDeviceName` via `Unmanaged<CFString>`; serialized all CoreAudio property listeners and shared state onto `DispatchQueue.main`; added `kAudioDevicePropertyVolumeScalar` fallback listener support and stopped observers when `listenToVolumeChanges` is `false`.
  * **Windows**: Marshaled WASAPI `IAudioEndpointVolumeCallback` notifications onto the Flutter main thread via a hidden `HWND_MESSAGE` dispatcher with mutex-guarded detachment; fixed `CoInitializeEx`/`CoUninitialize` pairing with `ScopedComInitializer`; stopped endpoint observation when `listenToVolumeChanges` is `false` and linked `ole32` in `CMakeLists.txt`.
  * **Linux**: Replaced all `system()`/`popen()` shell invocations with argument-array `g_spawn_sync` and `LC_ALL=C` to prevent command injection and locale decimal parsing failures; implemented real `pactl list sinks` audio output device enumeration; unified capabilities reporting and stopped polling timer when `listenToVolumeChanges` is `false`.
* **Native Architecture**: Refactored Android, iOS, macOS, Windows, and Linux native implementations into clean layered directories following strict One-Type-Per-File organization.
* **Example App**: Rewrote `example/` using `xue_hua_adaptive_sliding_layout`, `signal_wire`, and `xue_hua_file_operations` with responsive 4-branch navigation and modular Widget classes.

## 1.0.0

* Initial stable release of `xue_hua_navite_volume_controller` across Android, iOS, macOS, Windows, Linux, and Web.
* Added normalized volume control (`getVolume`, `setVolume`, `adjustVolume`, `stepVolume`, `volumeUp`, `volumeDown`, `getVolumeState`) and reactive `stateNotifier` / `onVolumeChanged` stream.
* Added multi-stream volume control on Android (`media`, `ring`, `alarm`, `notification`, `voiceCall`, `system`, `accessibility`, `dtmf`) via `AudioManager`.
* Added mute, unmute, and toggle mute (`isMuted`, `setMute`, `toggleMute`) with automatic software zero-volume fallback and pre-mute restoration for devices without hardware mute registers.
* Added Android ringer mode control (`normal`, `vibrate`, `silent`) and Do Not Disturb (`NotificationPolicy`) access checks and settings navigation.
* Added native system volume HUD visibility toggle (`setShowSystemUI`) on Android (`FLAG_SHOW_UI`) and iOS (`MPVolumeView`).
* Added physical hardware volume button interception (`setInterceptHardwareButtons`, `onHardwareButton`) on Android.
* Added audio output device enumeration and default output device switching (`getOutputDevices`, `getCurrentOutputDevice`, `setOutputDevice`).
* Added per-application session volume (`getAppVolume`, `setAppVolume`) on Windows (`ISimpleAudioVolume`) and Web, plus Web Audio API `GainNode` boost (`setWebGainBoost`, `getWebGainBoost`) up to 400%.
* Bundled Dart package skill under `skills/xue_hua_navite_volume_controller-usage/SKILL.md`.
