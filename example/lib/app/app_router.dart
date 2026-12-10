import 'package:material_ui/material_ui.dart';
import 'package:xue_hua_adaptive_sliding_layout/xue_hua_adaptive_sliding_layout.dart';

import '../pages/devices_streams_page.dart';
import '../pages/diagnostics_page.dart';
import '../pages/file_audio_test_page.dart';
import '../pages/volume_control_page.dart';

/// 创建基于 `xue_hua_adaptive_sliding_layout` 的自适应多分支路由实例。
AdaptiveRouter createAppRouter() {
  return AdaptiveRouter(
    initialLocation: '/volume',
    errorBuilder: (context, state) =>
        _RouteNotFoundPage(location: state.uri.toString()),
    routes: <AdaptiveRouteBase>[
      AdaptiveShellRoute(
        builder: (context, shell, child) =>
            _AdaptiveNavigationShell(shell: shell, child: child),
        branches: <AdaptiveBranch>[
          AdaptiveBranch(
            routes: <AdaptiveRoute>[
              AdaptiveRoute(
                path: '/volume',
                title: (_) => '音量控制',
                builder: (context, state) => const VolumeControlPage(),
              ),
            ],
          ),
          AdaptiveBranch(
            routes: <AdaptiveRoute>[
              AdaptiveRoute(
                path: '/file-test',
                title: (_) => '文件测试',
                builder: (context, state) => const FileAudioTestPage(),
              ),
            ],
          ),
          AdaptiveBranch(
            routes: <AdaptiveRoute>[
              AdaptiveRoute(
                path: '/devices',
                title: (_) => '设备多流',
                builder: (context, state) => const DevicesStreamsPage(),
              ),
            ],
          ),
          AdaptiveBranch(
            routes: <AdaptiveRoute>[
              AdaptiveRoute(
                path: '/diagnostics',
                title: (_) => '能力日志',
                builder: (context, state) => const DiagnosticsPage(),
              ),
            ],
          ),
        ],
      ),
    ],
  );
}

class _RouteNotFoundPage extends StatelessWidget {
  const _RouteNotFoundPage({required this.location});

  final String location;

  @override
  Widget build(BuildContext context) {
    final theme = Theme.of(context);
    return Scaffold(
      appBar: AppBar(title: const Text('页面未找到')),
      body: Center(
        child: Padding(
          padding: const EdgeInsets.all(24),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: <Widget>[
              Icon(
                Icons.explore_off_outlined,
                size: 56,
                color: theme.colorScheme.error,
              ),
              const SizedBox(height: 16),
              Text('未匹配到路由路径', style: theme.textTheme.titleLarge),
              const SizedBox(height: 8),
              SelectableText(
                location,
                style: theme.textTheme.bodyMedium?.copyWith(
                  color: theme.colorScheme.onSurfaceVariant,
                  fontFamily: 'monospace',
                ),
              ),
              const SizedBox(height: 24),
              FilledButton.icon(
                onPressed: () =>
                    AdaptiveRouter.of(context)
                        .pushNamedAndRemoveUntil('/volume', (_) => false),
                icon: const Icon(Icons.home_outlined),
                label: const Text('返回音量控制首页'),
              ),
            ],
          ),
        ),
      ),
    );
  }
}

class _AdaptiveNavigationShell extends StatelessWidget {
  const _AdaptiveNavigationShell({required this.shell, required this.child});

  final AdaptiveShellState shell;
  final Widget child;

  static const List<NavigationDestination> _destinations =
      <NavigationDestination>[
        NavigationDestination(
          icon: Icon(Icons.volume_up_outlined),
          selectedIcon: Icon(Icons.volume_up),
          label: '音量控制',
        ),
        NavigationDestination(
          icon: Icon(Icons.audio_file_outlined),
          selectedIcon: Icon(Icons.audio_file),
          label: '文件测试',
        ),
        NavigationDestination(
          icon: Icon(Icons.speaker_group_outlined),
          selectedIcon: Icon(Icons.speaker_group),
          label: '设备多流',
        ),
        NavigationDestination(
          icon: Icon(Icons.analytics_outlined),
          selectedIcon: Icon(Icons.analytics),
          label: '能力日志',
        ),
      ];

  static const List<NavigationRailDestination> _railDestinations =
      <NavigationRailDestination>[
        NavigationRailDestination(
          icon: Icon(Icons.volume_up_outlined),
          selectedIcon: Icon(Icons.volume_up),
          label: Text('音量控制'),
        ),
        NavigationRailDestination(
          icon: Icon(Icons.audio_file_outlined),
          selectedIcon: Icon(Icons.audio_file),
          label: Text('文件测试'),
        ),
        NavigationRailDestination(
          icon: Icon(Icons.speaker_group_outlined),
          selectedIcon: Icon(Icons.speaker_group),
          label: Text('设备多流'),
        ),
        NavigationRailDestination(
          icon: Icon(Icons.analytics_outlined),
          selectedIcon: Icon(Icons.analytics),
          label: Text('能力日志'),
        ),
      ];

  void _onDestinationSelected(int index) {
    shell.goBranch(index, initialLocation: index == shell.currentIndex);
  }

  @override
  Widget build(BuildContext context) {
    if (shell.isCompact) {
      return Scaffold(
        body: child,
        bottomNavigationBar: NavigationBar(
          selectedIndex: shell.currentIndex,
          onDestinationSelected: _onDestinationSelected,
          destinations: _destinations,
        ),
      );
    }

    return Scaffold(
      body: Row(
        children: <Widget>[
          NavigationRail(
            extended: shell.isExpanded,
            selectedIndex: shell.currentIndex,
            onDestinationSelected: _onDestinationSelected,
            labelType: shell.isExpanded
                ? NavigationRailLabelType.none
                : NavigationRailLabelType.all,
            leading: Padding(
              padding: const EdgeInsets.symmetric(vertical: 12),
              child: Icon(
                Icons.graphic_eq,
                color: Theme.of(context).colorScheme.primary,
              ),
            ),
            destinations: _railDestinations,
          ),
          const VerticalDivider(width: 1),
          Expanded(child: child),
        ],
      ),
    );
  }
}
