import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_navite_volume_controller/xue_hua_navite_volume_controller.dart';

import '../services/volume_app_service.dart';
import '../widgets/section_card.dart';
import '../widgets/status_badge.dart';

/// 分支 1：主音量控制页面（`/volume`）。
class VolumeControlPage extends StatelessWidget {
  const VolumeControlPage({super.key});

  @override
  Widget build(BuildContext context) {
    final service = Wire.find<VolumeAppService>();
    final theme = Theme.of(context);

    return Scaffold(
      appBar: AppBar(
        title: const Text('音量控制'),
        actions: <Widget>[
          IconButton(
            tooltip: '刷新状态',
            onPressed: service.refreshAll,
            icon: const Icon(Icons.refresh),
          ),
        ],
      ),
      body: SignalBuilder(
        builder: (context) {
          final state = service.volumeState.value;
          final caps = service.capabilities.value;
          final error = service.lastError.value;
          final showHud = service.showSystemUI.value;
          final percentage = service.volumePercentage.value;

          return ListView(
            padding: const EdgeInsets.all(16),
            children: <Widget>[
              if (error != null) ...<Widget>[
                Card(
                  color: theme.colorScheme.errorContainer,
                  margin: const EdgeInsets.only(bottom: 12),
                  child: Padding(
                    padding: const EdgeInsets.all(12),
                    child: Text(
                      error,
                      style: TextStyle(
                        color: theme.colorScheme.onErrorContainer,
                      ),
                    ),
                  ),
                ),
              ],
              SectionCard(
                title: '主音量',
                subtitle: '当前输出：${service.activeDeviceName.value}',
                trailing: StatusBadge(
                  label: state.isMuted ? '已静音' : '正常输出',
                  active: !state.isMuted,
                  icon: state.isMuted ? Icons.volume_off : Icons.volume_up,
                ),
                child: Column(
                  children: <Widget>[
                    const SizedBox(height: 4),
                    Row(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: <Widget>[
                        Icon(
                          state.isMuted
                              ? Icons.volume_off_rounded
                              : percentage < 40
                              ? Icons.volume_down_rounded
                              : Icons.volume_up_rounded,
                          size: 40,
                          color: state.isMuted
                              ? theme.colorScheme.error
                              : theme.colorScheme.primary,
                        ),
                        const SizedBox(width: 12),
                        Text(
                          '$percentage%',
                          style: theme.textTheme.displaySmall?.copyWith(
                            fontWeight: FontWeight.bold,
                          ),
                        ),
                      ],
                    ),
                    const SizedBox(height: 8),
                    Slider(
                      value: state.volume.clamp(0.0, 1.0),
                      onChanged: service.setMasterVolume,
                    ),
                    const SizedBox(height: 8),
                    Row(
                      mainAxisAlignment: MainAxisAlignment.spaceEvenly,
                      children: <Widget>[
                        FilledButton.tonalIcon(
                          onPressed: () =>
                              service.stepVolume(VolumeDirection.down),
                          icon: const Icon(Icons.remove),
                          label: const Text('音量 -'),
                        ),
                        FilledButton.icon(
                          onPressed: service.toggleMute,
                          icon: Icon(
                            state.isMuted ? Icons.volume_up : Icons.volume_off,
                          ),
                          label: Text(state.isMuted ? '取消静音' : '一键静音'),
                        ),
                        FilledButton.tonalIcon(
                          onPressed: () =>
                              service.stepVolume(VolumeDirection.up),
                          icon: const Icon(Icons.add),
                          label: const Text('音量 +'),
                        ),
                      ],
                    ),
                  ],
                ),
              ),
              const SizedBox(height: 16),
              SectionCard(
                title: '快捷预设',
                subtitle: '一键切换到常用音量挡位',
                child: Wrap(
                  spacing: 10,
                  runSpacing: 10,
                  children: <Widget>[
                    _QuickPresetButton(
                      label: '0%',
                      selected: percentage == 0,
                      onPressed: () => service.setMasterVolume(0.0),
                    ),
                    _QuickPresetButton(
                      label: '30%',
                      selected: (percentage - 30).abs() <= 2,
                      onPressed: () => service.setMasterVolume(0.3),
                    ),
                    _QuickPresetButton(
                      label: '60%',
                      selected: (percentage - 60).abs() <= 2,
                      onPressed: () => service.setMasterVolume(0.6),
                    ),
                    _QuickPresetButton(
                      label: '100%',
                      selected: percentage == 100,
                      onPressed: () => service.setMasterVolume(1.0),
                    ),
                  ],
                ),
              ),
              if (caps?.supportsSystemUIControl ?? false) ...<Widget>[
                const SizedBox(height: 16),
                SectionCard(
                  title: '系统音量 HUD',
                  subtitle: '控制代码调节音量时是否弹出系统原生音量浮层',
                  child: SwitchListTile(
                    contentPadding: EdgeInsets.zero,
                    title: const Text('显示系统音量 HUD'),
                    subtitle: Text(showHud ? '当前：显示原生浮层' : '当前：静默调节不弹出浮层'),
                    value: showHud,
                    onChanged: service.setShowSystemUI,
                  ),
                ),
              ],
            ],
          );
        },
      ),
    );
  }
}

class _QuickPresetButton extends StatelessWidget {
  const _QuickPresetButton({
    required this.label,
    required this.selected,
    required this.onPressed,
  });

  final String label;
  final bool selected;
  final VoidCallback onPressed;

  @override
  Widget build(BuildContext context) {
    if (selected) {
      return FilledButton(onPressed: onPressed, child: Text(label));
    }
    return OutlinedButton(onPressed: onPressed, child: Text(label));
  }
}
