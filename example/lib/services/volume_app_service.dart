import 'dart:async';

import 'package:flutter/foundation.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_navite_volume_controller/xue_hua_navite_volume_controller.dart';

/// 全局音量控制服务，基于 `signal_wire` 的 [WireService] 自动管理响应式信号生命周期。
class VolumeAppService extends WireService with VolumeControllerListener {
  final XueHuaNaviteVolumeController _controller =
      XueHuaNaviteVolumeController.instance;

  late final FlutterSignal<bool> isLoading;
  late final FlutterSignal<String?> lastError;
  late final FlutterSignal<VolumeState> volumeState;
  late final FlutterSignal<VolumeCapabilities?> capabilities;
  late final FlutterSignal<Map<VolumeStreamType, double>> streamVolumes;
  late final FlutterSignal<List<AudioDeviceInfo>> outputDevices;
  late final FlutterSignal<RingerMode> ringerMode;
  late final FlutterSignal<bool> hasDndAccess;
  late final FlutterSignal<bool> showSystemUI;
  late final FlutterSignal<bool> interceptHardwareButtons;
  late final FlutterSignal<double> appVolume;
  late final FlutterSignal<double> webGainBoost;
  late final FlutterSignal<List<String>> eventLogs;

  late final FlutterComputed<int> volumePercentage;
  late final FlutterComputed<bool> isAndroidPlatform;
  late final FlutterComputed<String> activeDeviceName;

  @override
  void onInit() {
    super.onInit();
    isLoading = createSignal<bool>(true);
    lastError = createSignal<String?>(null);
    volumeState = createSignal<VolumeState>(
      const VolumeState(volume: 0.5, isMuted: false),
    );
    capabilities = createSignal<VolumeCapabilities?>(null);
    streamVolumes = createSignal<Map<VolumeStreamType, double>>(
      const <VolumeStreamType, double>{},
    );
    outputDevices = createSignal<List<AudioDeviceInfo>>(
      const <AudioDeviceInfo>[],
    );
    ringerMode = createSignal<RingerMode>(RingerMode.normal);
    hasDndAccess = createSignal<bool>(true);
    showSystemUI = createSignal<bool>(false);
    interceptHardwareButtons = createSignal<bool>(false);
    appVolume = createSignal<double>(1.0);
    webGainBoost = createSignal<double>(1.0);
    eventLogs = createSignal<List<String>>(const <String>[]);

    volumePercentage = createComputed<int>(() => volumeState.value.percentage);
    isAndroidPlatform = createComputed<bool>(
      () => capabilities.value?.platform == 'android',
    );
    activeDeviceName = createComputed<String>(
      () => volumeState.value.outputDeviceName ?? '默认音频输出',
    );

    _controller.addListener(this);
    autoDispose(() {
      _controller.removeListener(this);
    });
    autoDispose(() {
      unawaited(_controller.dispose());
    });

    unawaited(initialize());
  }

  Future<void> initialize() async {
    isLoading.value = true;
    lastError.value = null;
    try {
      final initialState = await _controller.initialize(
        VolumeControllerConfig(
          defaultStream: VolumeStreamType.media,
          showSystemUI: showSystemUI.value,
          interceptHardwareButtons: interceptHardwareButtons.value,
          listenToVolumeChanges: true,
        ),
      );
      volumeState.value = initialState;
      await refreshAll();
      appendLog('初始化完成：音量 ${initialState.percentage}%');
    } catch (error) {
      lastError.value = '初始化失败：$error';
      appendLog('初始化异常：$error');
    } finally {
      isLoading.value = false;
    }
  }

  Future<void> refreshAll() async {
    try {
      final caps = await _controller.getCapabilities();
      final state = await _controller.getVolumeState();
      final streams = await _controller.getAllStreamVolumes();
      final devices = await _controller.getOutputDevices();
      final ringer = await _controller.getRingerMode();
      final dnd = await _controller.hasDoNotDisturbAccess();
      final currentAppVol = await _controller.getAppVolume();
      final currentGain = await _controller.getWebGainBoost();

      capabilities.value = caps;
      volumeState.value = state;
      streamVolumes.value = streams;
      outputDevices.value = devices;
      ringerMode.value = ringer;
      hasDndAccess.value = dnd;
      appVolume.value = currentAppVol;
      webGainBoost.value = currentGain;
      lastError.value = null;
    } catch (error) {
      lastError.value = '刷新状态失败：$error';
      appendLog('刷新异常：$error');
    }
  }

  Future<void> setMasterVolume(double value) async {
    try {
      final updated = await _controller.setVolume(
        value.clamp(0.0, 1.0),
        showSystemUI: showSystemUI.value,
      );
      volumeState.value = updated;
      lastError.value = null;
    } catch (error) {
      lastError.value = '设置音量失败：$error';
    }
  }

  Future<void> stepVolume(VolumeDirection direction) async {
    try {
      final updated = await _controller.stepVolume(
        direction,
        showSystemUI: showSystemUI.value,
      );
      volumeState.value = updated;
      lastError.value = null;
    } catch (error) {
      lastError.value = '步进音量失败：$error';
    }
  }

  Future<void> toggleMute() async {
    try {
      final updated = await _controller.toggleMute(
        showSystemUI: showSystemUI.value,
      );
      volumeState.value = updated;
      lastError.value = null;
    } catch (error) {
      lastError.value = '切换静音失败：$error';
    }
  }

  Future<void> setShowSystemUI(bool show) async {
    try {
      await _controller.setShowSystemUI(show);
      showSystemUI.value = show;
      appendLog('系统音量 HUD：${show ? "显示" : "隐藏"}');
    } catch (error) {
      lastError.value = '切换系统 HUD 失败：$error';
    }
  }

  Future<void> setInterceptHardwareButtons(bool intercept) async {
    try {
      await _controller.setInterceptHardwareButtons(intercept);
      interceptHardwareButtons.value = intercept;
      appendLog('硬件音量键拦截：${intercept ? "开启" : "关闭"}');
    } catch (error) {
      lastError.value = '切换硬件按键拦截失败：$error';
    }
  }

  Future<void> setStreamVolume(VolumeStreamType stream, double value) async {
    try {
      final updated = await _controller.setVolume(
        value.clamp(0.0, 1.0),
        stream: stream,
        showSystemUI: showSystemUI.value,
      );
      final nextMap = Map<VolumeStreamType, double>.from(streamVolumes.value);
      nextMap[stream] = updated.volume;
      streamVolumes.value = nextMap;
      if (stream == VolumeStreamType.media) {
        volumeState.value = updated;
      }
    } catch (error) {
      lastError.value = '设置音轨音量失败：$error';
    }
  }

  Future<void> setRingerMode(RingerMode mode) async {
    try {
      if (mode == RingerMode.silent && !hasDndAccess.value) {
        lastError.value = '切换到静音响铃模式需要先开启勿扰权限（Notification Policy）';
        appendLog('切换响铃模式被拒绝：缺少勿扰权限');
        return;
      }
      final updated = await _controller.setRingerMode(mode);
      ringerMode.value = updated;
      lastError.value = null;
      appendLog('响铃模式切换为：${updated.wireName}');
    } catch (error) {
      lastError.value = '切换响铃模式失败：$error';
      appendLog('响铃模式异常：$error');
    }
  }

  Future<void> requestDndAccess() async {
    try {
      await _controller.requestDoNotDisturbAccess();
      hasDndAccess.value = await _controller.hasDoNotDisturbAccess();
      appendLog('已跳转系统勿扰权限设置页');
    } catch (error) {
      lastError.value = '打开勿扰权限设置失败：$error';
    }
  }

  Future<void> selectOutputDevice(AudioDeviceInfo device) async {
    try {
      final ok = await _controller.setOutputDevice(device.id);
      if (ok) {
        appendLog('已切换输出设备：${device.name}');
        await refreshAll();
      } else {
        lastError.value = '当前平台不支持切换输出设备或切换失败';
      }
    } catch (error) {
      lastError.value = '切换输出设备失败：$error';
    }
  }

  Future<void> setAppVolume(double value) async {
    try {
      final updated = await _controller.setAppVolume(value.clamp(0.0, 1.0));
      appVolume.value = updated;
      lastError.value = null;
    } catch (error) {
      lastError.value = '设置应用内音量失败：$error';
    }
  }

  Future<void> setWebGainBoost(double gain) async {
    try {
      final updated = await _controller.setWebGainBoost(gain.clamp(0.0, 4.0));
      webGainBoost.value = updated;
      lastError.value = null;
      appendLog('Web 增益放大：${(updated * 100).round()}%');
    } catch (error) {
      lastError.value = '设置 Web 增益失败：$error';
    }
  }

  void clearLogs() {
    eventLogs.value = const <String>[];
  }

  void appendLog(String message) {
    final now = DateTime.now();
    final hh = now.hour.toString().padLeft(2, '0');
    final mm = now.minute.toString().padLeft(2, '0');
    final ss = now.second.toString().padLeft(2, '0');
    final entry = '[$hh:$mm:$ss] $message';
    final next = <String>[entry, ...eventLogs.value];
    eventLogs.value = next.length > 80 ? next.sublist(0, 80) : next;
  }

  @override
  void onVolumeChanged(VolumeChangeEvent event) {
    volumeState.value = event.state;
    if (event.state.streamType != VolumeStreamType.media ||
        streamVolumes.value.containsKey(event.state.streamType)) {
      final nextMap = Map<VolumeStreamType, double>.from(streamVolumes.value);
      nextMap[event.state.streamType] = event.state.volume;
      streamVolumes.value = nextMap;
    }
    if (event.state.ringerMode != RingerMode.unknown) {
      ringerMode.value = event.state.ringerMode;
    }
    final mutedText = event.isMuted ? '静音' : '正常';
    appendLog(
      '音量变化(${event.reason})：${event.state.percentage}% ($mutedText) · ${event.streamType.wireName}',
    );
  }

  @override
  void onHardwareVolumeButtonPressed(VolumeButtonEvent event) {
    appendLog(
      '硬件按键：${event.direction.wireName} · ${event.action.wireName} · 已拦截=${event.intercepted}',
    );
  }

  String get platformScopeDescription {
    if (kIsWeb) {
      return 'Web 平台：应用内音量同步页面内所有 <audio>/<video> 元素，Web 增益通过 WebAudio GainNode 支持 0%~400% 放大。';
    }
    final platform = capabilities.value?.platform ?? 'unknown';
    if (platform == 'windows') {
      return 'Windows 平台：应用内音量通过 ISimpleAudioVolume 独立控制本进程音量；Web 增益仅在 Web 生效。';
    }
    return '当前平台（$platform）：应用内音量映射至系统主/媒体音量；Web 增益放大仅在 Web 平台生效。';
  }
}
