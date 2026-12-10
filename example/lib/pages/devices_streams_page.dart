import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_navite_volume_controller/xue_hua_navite_volume_controller.dart';

import '../services/volume_app_service.dart';
import '../widgets/section_card.dart';
import '../widgets/status_badge.dart';

/// 分支 3：音频输出设备与 Android 多流控制页面（`/devices`）。
class DevicesStreamsPage extends StatelessWidget {
  const DevicesStreamsPage({super.key});

  @override
  Widget build(BuildContext context) {
    final service = Wire.find<VolumeAppService>();
    final theme = Theme.of(context);

    return Scaffold(
      appBar: AppBar(
        title: const Text('设备与多流'),
        actions: <Widget>[
          IconButton(
            tooltip: '刷新设备与音轨',
            onPressed: service.refreshAll,
            icon: const Icon(Icons.refresh),
          ),
        ],
      ),
      body: SignalBuilder(
        builder: (context) {
          final devices = service.outputDevices.value;
          final caps = service.capabilities.value;
          final canSelectDevice = caps?.supportsDeviceSelection ?? false;
          final isAndroid = service.isAndroidPlatform.value;
          final streams = service.streamVolumes.value;
          final currentRinger = service.ringerMode.value;
          final dndGranted = service.hasDndAccess.value;

          return ListView(
            padding: const EdgeInsets.all(16),
            children: <Widget>[
              SectionCard(
                title: '音频输出设备',
                subtitle: canSelectDevice
                    ? '点击任意设备可切换当前默认输出'
                    : '当前平台支持查看输出设备（不支持代码直接切换）',
                trailing: StatusBadge(
                  label: '${devices.length} 台设备',
                  active: devices.isNotEmpty,
                ),
                child: devices.isEmpty
                    ? const Text('未检测到可用音频输出设备')
                    : Column(
                        children: <Widget>[
                          for (final device in devices)
                            _DeviceTile(
                              device: device,
                              canSelect: canSelectDevice,
                              onTap: () => service.selectOutputDevice(device),
                            ),
                        ],
                      ),
              ),
              const SizedBox(height: 16),
              if (isAndroid) ...<Widget>[
                SectionCard(
                  title: 'Android 多音轨音量',
                  subtitle: '独立调节媒体、铃声、闹钟、通知等音轨',
                  child: Column(
                    children: <Widget>[
                      for (final entry in streams.entries)
                        _StreamSliderTile(
                          stream: entry.key,
                          volume: entry.value,
                          onChanged: (val) =>
                              service.setStreamVolume(entry.key, val),
                        ),
                    ],
                  ),
                ),
                const SizedBox(height: 16),
                SectionCard(
                  title: 'Android 响铃模式与勿扰权限',
                  subtitle: '切换到静音模式需要先授予通知策略（勿扰）权限',
                  trailing: StatusBadge(
                    label: dndGranted ? '已授权勿扰' : '未授权勿扰',
                    active: dndGranted,
                  ),
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: <Widget>[
                      SegmentedButton<RingerMode>(
                        segments: const <ButtonSegment<RingerMode>>[
                          ButtonSegment<RingerMode>(
                            value: RingerMode.normal,
                            label: Text('响铃'),
                            icon: Icon(Icons.notifications_active),
                          ),
                          ButtonSegment<RingerMode>(
                            value: RingerMode.vibrate,
                            label: Text('震动'),
                            icon: Icon(Icons.vibration),
                          ),
                          ButtonSegment<RingerMode>(
                            value: RingerMode.silent,
                            label: Text('静音'),
                            icon: Icon(Icons.notifications_off),
                          ),
                        ],
                        selected: <RingerMode>{
                          currentRinger == RingerMode.unknown
                              ? RingerMode.normal
                              : currentRinger,
                        },
                        onSelectionChanged: (selected) {
                          if (selected.isNotEmpty) {
                            service.setRingerMode(selected.first);
                          }
                        },
                      ),
                      const SizedBox(height: 12),
                      OutlinedButton.icon(
                        onPressed: service.requestDndAccess,
                        icon: const Icon(Icons.do_not_disturb_on),
                        label: const Text('前往系统勿扰权限设置'),
                      ),
                    ],
                  ),
                ),
              ] else
                SectionCard(
                  title: '多音轨与响铃模式',
                  child: Text(
                    '多音轨独立调节、响铃模式与勿扰权限为 Android 平台专属能力，当前平台（${caps?.platform ?? "未知"}）采用统一主音量输出。',
                    style: theme.textTheme.bodyMedium?.copyWith(
                      color: theme.colorScheme.onSurfaceVariant,
                    ),
                  ),
                ),
            ],
          );
        },
      ),
    );
  }
}

class _DeviceTile extends StatelessWidget {
  const _DeviceTile({
    required this.device,
    required this.canSelect,
    required this.onTap,
  });

  final AudioDeviceInfo device;
  final bool canSelect;
  final VoidCallback onTap;

  @override
  Widget build(BuildContext context) {
    final iconData = switch (device.route) {
      AudioOutputRoute.bluetooth => Icons.bluetooth_audio,
      AudioOutputRoute.wiredHeadset => Icons.headphones,
      AudioOutputRoute.usb => Icons.usb,
      AudioOutputRoute.hdmi => Icons.tv,
      AudioOutputRoute.airPlay => Icons.airplay,
      AudioOutputRoute.earpiece => Icons.phone_in_talk,
      _ => Icons.speaker,
    };

    return ListTile(
      contentPadding: EdgeInsets.zero,
      leading: Icon(iconData),
      title: Text(device.name),
      subtitle: Text('路由类型：${device.route.wireName}'),
      trailing: device.isDefault
          ? const StatusBadge(label: '默认设备', active: true, icon: Icons.check)
          : canSelect
          ? TextButton(onPressed: onTap, child: const Text('切换'))
          : null,
      onTap: canSelect && !device.isDefault ? onTap : null,
    );
  }
}

class _StreamSliderTile extends StatelessWidget {
  const _StreamSliderTile({
    required this.stream,
    required this.volume,
    required this.onChanged,
  });

  final VolumeStreamType stream;
  final double volume;
  final ValueChanged<double> onChanged;

  @override
  Widget build(BuildContext context) {
    final label = switch (stream) {
      VolumeStreamType.media => '媒体音轨',
      VolumeStreamType.ring => '来电铃声',
      VolumeStreamType.alarm => '闹钟音轨',
      VolumeStreamType.notification => '系统通知',
      VolumeStreamType.voiceCall => '通话语音',
      VolumeStreamType.system => '系统音效',
      VolumeStreamType.accessibility => '无障碍语音',
      VolumeStreamType.dtmf => '拨号按键音',
    };

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: <Widget>[
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: <Widget>[Text(label), Text('${(volume * 100).round()}%')],
        ),
        Slider(value: volume.clamp(0.0, 1.0), onChanged: onChanged),
      ],
    );
  }
}
