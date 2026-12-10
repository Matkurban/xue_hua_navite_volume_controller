import 'package:flutter/foundation.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_file_operations/xue_hua_file_operations.dart';

import '../services/volume_app_service.dart';

/// 文件与音频测试页面控制器，负责通过 `xue_hua_file_operations` 选择音频文件并联动音量测试。
class AudioFileTestController extends WireController {
  final XueHuaFileOperations _fileOps = XueHuaFileOperations.instance;

  late final FlutterSignal<PlatformFile?> selectedFile;
  late final FlutterSignal<bool> isPicking;
  late final FlutterSignal<String?> errorMessage;
  late final FlutterSignal<String?> statusMessage;

  late final FlutterComputed<String> fileExtension;
  late final FlutterComputed<String> formattedFileSize;

  VolumeAppService get volumeService => Wire.find<VolumeAppService>();

  @override
  void onInit() {
    super.onInit();
    selectedFile = createSignal<PlatformFile?>(null);
    isPicking = createSignal<bool>(false);
    errorMessage = createSignal<String?>(null);
    statusMessage = createSignal<String?>(null);

    fileExtension = createComputed<String>(() {
      final file = selectedFile.value;
      if (file == null) return '-';
      final dotIndex = file.name.lastIndexOf('.');
      if (dotIndex < 0 || dotIndex == file.name.length - 1) {
        return '未知';
      }
      return file.name.substring(dotIndex + 1).toUpperCase();
    });

    formattedFileSize = createComputed<String>(() {
      final file = selectedFile.value;
      if (file == null) return '-';
      final bytes = file.size;
      if (bytes < 1024) return '$bytes B';
      if (bytes < 1024 * 1024) {
        return '${(bytes / 1024).toStringAsFixed(1)} KB';
      }
      return '${(bytes / (1024 * 1024)).toStringAsFixed(2)} MB';
    });
  }

  Future<void> pickAudioFile() async {
    if (isPicking.value) return;
    isPicking.value = true;
    errorMessage.value = null;
    statusMessage.value = null;
    try {
      final picked = await _fileOps.pickFile(
        type: FileType.audio,
        withData: kIsWeb,
        dialogTitle: '选择音频测试文件',
      );
      if (picked == null) {
        statusMessage.value = '已取消选择文件';
        return;
      }
      selectedFile.value = picked;
      statusMessage.value = '已加载音频文件：${picked.name}';
      volumeService.appendLog(
        '已选择测试音频：${picked.name} (${formattedFileSize.value})',
      );
    } on FileOperationsException catch (error) {
      errorMessage.value = '文件选择失败（${error.code.name}）：${error.message}';
      volumeService.appendLog('文件选择异常：${error.code.name} - ${error.message}');
    } catch (error) {
      errorMessage.value = '发生未知错误：$error';
      volumeService.appendLog('文件选择未知异常：$error');
    } finally {
      isPicking.value = false;
    }
  }

  void clearSelectedFile() {
    selectedFile.value = null;
    errorMessage.value = null;
    statusMessage.value = '已清除当前音频文件';
  }
}
