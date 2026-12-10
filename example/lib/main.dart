import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';

import 'app/volume_controller_example_app.dart';
import 'services/volume_app_service.dart';

void main() {
  WidgetsFlutterBinding.ensureInitialized();
  Wire.put<VolumeAppService>(VolumeAppService());
  runApp(const VolumeControllerExampleApp());
}
