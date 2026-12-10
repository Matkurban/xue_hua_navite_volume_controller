import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';

import '../services/volume_app_service.dart';
import '../widgets/section_card.dart';
import '../widgets/status_badge.dart';

/// 分支 4：平台能力诊断与实时事件日志页面（`/diagnostics`）。
class DiagnosticsPage extends StatelessWidget {
  const DiagnosticsPage({super.key});

  @override
  Widget build(BuildContext context) {
    final service = Wire.find<VolumeAppService>();
    final theme = Theme.of(context);

    return Scaffold(
      appBar: AppBar(
        title: const Text('能力与日志'),
        actions: <Widget>[
          IconButton(
            tooltip: '刷新诊断信息',
            onPressed: service.refreshAll,
            icon: const Icon(Icons.refresh),
          ),
        ],
      ),
      body: SignalBuilder(
        builder: (context) {
          final caps = service.capabilities.value;
          final interceptKeys = service.interceptHardwareButtons.value;
          final logs = service.eventLogs.value;

          return ListView(
            padding: const EdgeInsets.all(16),
            children: <Widget>[
              SectionCard(
                title: '平台能力摘要',
                subtitle: caps?.audioBackend ?? '正在读取音频后端...',
                trailing: StatusBadge(
                  label: caps?.platform ?? '未知',
                  active: caps != null,
                ),
                child: caps == null
                    ? const Center(child: CircularProgressIndicator())
                    : Column(
                        children: <Widget>[
                          _CapabilityItem(
                            label: '系统主音量控制',
                            supported: caps.supportsSystemVolumeControl,
                          ),
                          _CapabilityItem(
                            label: '静音与取消静音',
                            supported: caps.supportsMuteControl,
                          ),
                          _CapabilityItem(
                            label: '实时音量变化监听',
                            supported: caps.supportsVolumeChangeListening,
                          ),
                          _CapabilityItem(
                            label: '系统音量 HUD 开关',
                            supported: caps.supportsSystemUIControl,
                          ),
                          _CapabilityItem(
                            label: '物理音量键拦截',
                            supported: caps.supportsHardwareButtonInterception,
                          ),
                          _CapabilityItem(
                            label: '多音轨独立控制',
                            supported: caps.supportsMultipleStreamTypes,
                          ),
                          _CapabilityItem(
                            label: '输出设备枚举与切换',
                            supported:
                                caps.supportsAudioDeviceListing &&
                                caps.supportsDeviceSelection,
                          ),
                          _CapabilityItem(
                            label: '应用内独立音量',
                            supported: caps.supportsAppVolumeControl,
                          ),
                        ],
                      ),
              ),
              if (caps?.supportsHardwareButtonInterception ??
                  false) ...<Widget>[
                const SizedBox(height: 16),
                SectionCard(
                  title: 'Android 硬件音量键拦截',
                  subtitle: '开启后按下物理音量键仅回调事件日志，不改变系统音量',
                  child: SwitchListTile(
                    contentPadding: EdgeInsets.zero,
                    title: const Text('拦截物理音量键'),
                    value: interceptKeys,
                    onChanged: service.setInterceptHardwareButtons,
                  ),
                ),
              ],
              const SizedBox(height: 16),
              SectionCard(
                title: '实时事件日志',
                subtitle: '记录音量变化、输出路由切换与物理按键回调',
                trailing: Row(
                  mainAxisSize: MainAxisSize.min,
                  children: <Widget>[
                    TextButton(
                      onPressed: service.refreshAll,
                      child: const Text('刷新'),
                    ),
                    TextButton(
                      onPressed: logs.isEmpty ? null : service.clearLogs,
                      child: const Text('清空'),
                    ),
                  ],
                ),
                child: logs.isEmpty
                    ? Text(
                        '暂无事件日志，调节音量或切换设备后将实时显示在这里。',
                        style: theme.textTheme.bodyMedium?.copyWith(
                          color: theme.colorScheme.onSurfaceVariant,
                        ),
                      )
                    : Column(
                        crossAxisAlignment: CrossAxisAlignment.start,
                        children: <Widget>[
                          for (final line in logs)
                            Padding(
                              padding: const EdgeInsets.symmetric(vertical: 3),
                              child: Text(
                                line,
                                style: theme.textTheme.bodySmall?.copyWith(
                                  fontFamily: 'monospace',
                                ),
                              ),
                            ),
                        ],
                      ),
              ),
            ],
          );
        },
      ),
    );
  }
}

class _CapabilityItem extends StatelessWidget {
  const _CapabilityItem({required this.label, required this.supported});

  final String label;
  final bool supported;

  @override
  Widget build(BuildContext context) {
    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 4),
      child: Row(
        children: <Widget>[
          Expanded(child: Text(label)),
          StatusBadge(
            label: supported ? '支持' : '不支持',
            active: supported,
            icon: supported ? Icons.check : Icons.close,
          ),
        ],
      ),
    );
  }
}
