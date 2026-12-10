import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_adaptive_sliding_layout/xue_hua_adaptive_sliding_layout.dart';

import '../services/volume_app_service.dart';
import 'app_router.dart';

/// 示例应用根组件，使用 `MaterialApp.router` 与 `AdaptiveRouter` 驱动自适应多分支导航。
class VolumeControllerExampleApp extends StatefulWidget {
  const VolumeControllerExampleApp({super.key});

  @override
  State<VolumeControllerExampleApp> createState() =>
      _VolumeControllerExampleAppState();
}

class _VolumeControllerExampleAppState
    extends State<VolumeControllerExampleApp> {
  late final AdaptiveRouter _router;

  @override
  void initState() {
    super.initState();
    Wire.putIfAbsent<VolumeAppService>(VolumeAppService.new);
    _router = createAppRouter();
  }

  @override
  void dispose() {
    _router.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return MaterialApp.router(
      title: '雪花音量控制示例',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        colorScheme: ColorScheme.fromSeed(
          seedColor: const Color(0xFF1A6EE5),
          brightness: Brightness.light,
        ),
        useMaterial3: true,
      ),
      darkTheme: ThemeData(
        colorScheme: ColorScheme.fromSeed(
          seedColor: const Color(0xFF5A9CFF),
          brightness: Brightness.dark,
        ),
        useMaterial3: true,
      ),
      themeMode: ThemeMode.system,
      routerConfig: _router,
    );
  }
}
