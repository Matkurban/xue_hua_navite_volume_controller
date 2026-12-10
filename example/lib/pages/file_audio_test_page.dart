import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';

import '../controllers/audio_file_test_controller.dart';
import '../widgets/section_card.dart';
import '../widgets/status_badge.dart';

/// 分支 2：文件与音频测试页面（`/file-test`）。
class FileAudioTestPage extends WireView<AudioFileTestController> {
  const FileAudioTestPage({super.key});

  @override
  AudioFileTestController wire() => AudioFileTestController();

  @override
  Widget build(BuildContext context) {
    final ctrl = controllerOf(context);
    final service = ctrl.volumeService;
    final theme = Theme.of(context);

    return Scaffold(
      appBar: AppBar(title: const Text('文件与音频测试')),
      body: SignalBuilder(
        builder: (context) {
          final file = ctrl.selectedFile.value;
          final picking = ctrl.isPicking.value;
          final error = ctrl.errorMessage.value;
          final status = ctrl.statusMessage.value;
          final currentAppVol = service.appVolume.value;
          final currentGain = service.webGainBoost.value;

          return ListView(
            padding: const EdgeInsets.all(16),
            children: <Widget>[
              SectionCard(
                title: '本地音频文件选择',
                subtitle: '通过 xue_hua_file_operations 选择音频文件并查看元数据',
                trailing: StatusBadge(
                  label: file == null ? '未选择' : '已加载',
                  active: file != null,
                  icon: file == null ? Icons.audio_file_outlined : Icons.check,
                ),
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: <Widget>[
                    Wrap(
                      spacing: 12,
                      runSpacing: 8,
                      children: <Widget>[
                        FilledButton.icon(
                          onPressed: picking ? null : ctrl.pickAudioFile,
                          icon: picking
                              ? const SizedBox(
                                  width: 16,
                                  height: 16,
                                  child: CircularProgressIndicator(
                                    strokeWidth: 2,
                                  ),
                                )
                              : const Icon(Icons.folder_open),
                          label: Text(picking ? '正在选择...' : '选择音频文件'),
                        ),
                        if (file != null)
                          OutlinedButton.icon(
                            onPressed: ctrl.clearSelectedFile,
                            icon: const Icon(Icons.clear),
                            label: const Text('清除重选'),
                          ),
                      ],
                    ),
                    if (error != null) ...<Widget>[
                      const SizedBox(height: 12),
                      Text(
                        error,
                        style: TextStyle(color: theme.colorScheme.error),
                      ),
                    ],
                    if (status != null && error == null) ...<Widget>[
                      const SizedBox(height: 12),
                      Text(
                        status,
                        style: TextStyle(
                          color: theme.colorScheme.onSurfaceVariant,
                        ),
                      ),
                    ],
                    if (file != null) ...<Widget>[
                      const SizedBox(height: 14),
                      _FileMetaRow(label: '文件名', value: file.name),
                      _FileMetaRow(
                        label: '扩展名',
                        value: ctrl.fileExtension.value,
                      ),
                      _FileMetaRow(
                        label: '文件大小',
                        value: ctrl.formattedFileSize.value,
                      ),
                      _FileMetaRow(
                        label: '路径 / 数据',
                        value: file.path != null && file.path!.isNotEmpty
                            ? file.path!
                            : file.hasBytes
                            ? 'Web 内存字节数据（${file.bytes!.length} 字节）'
                            : '无本地路径',
                      ),
                    ],
                  ],
                ),
              ),
              const SizedBox(height: 16),
              SectionCard(
                title: '应用内独立音量与 Web 增益',
                subtitle: service.platformScopeDescription,
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: <Widget>[
                    Row(
                      mainAxisAlignment: MainAxisAlignment.spaceBetween,
                      children: <Widget>[
                        const Text('应用内独立音量（setAppVolume）'),
                        Text(
                          '${(currentAppVol * 100).round()}%',
                          style: theme.textTheme.titleSmall?.copyWith(
                            fontWeight: FontWeight.bold,
                          ),
                        ),
                      ],
                    ),
                    Slider(
                      value: currentAppVol.clamp(0.0, 1.0),
                      onChanged: service.setAppVolume,
                    ),
                    const SizedBox(height: 12),
                    Row(
                      mainAxisAlignment: MainAxisAlignment.spaceBetween,
                      children: <Widget>[
                        const Text('Web 增益放大（setWebGainBoost）'),
                        Text(
                          '${currentGain.toStringAsFixed(2)}x (${(currentGain * 100).round()}%)',
                          style: theme.textTheme.titleSmall?.copyWith(
                            fontWeight: FontWeight.bold,
                          ),
                        ),
                      ],
                    ),
                    Slider(
                      value: currentGain.clamp(0.0, 4.0),
                      min: 0.0,
                      max: 4.0,
                      divisions: 40,
                      onChanged: service.setWebGainBoost,
                    ),
                    Align(
                      alignment: Alignment.centerRight,
                      child: TextButton(
                        onPressed: () => service.setWebGainBoost(1.0),
                        child: const Text('重置增益为 1.0x'),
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

class _FileMetaRow extends StatelessWidget {
  const _FileMetaRow({required this.label, required this.value});

  final String label;
  final String value;

  @override
  Widget build(BuildContext context) {
    final theme = Theme.of(context);
    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 4),
      child: Row(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: <Widget>[
          SizedBox(
            width: 84,
            child: Text(
              label,
              style: theme.textTheme.bodyMedium?.copyWith(
                color: theme.colorScheme.onSurfaceVariant,
              ),
            ),
          ),
          Expanded(
            child: SelectableText(value, style: theme.textTheme.bodyMedium),
          ),
        ],
      ),
    );
  }
}
