import Flutter
import Foundation

/// Native iOS implementation of `xue_hua_navite_volume_controller`.
public class XueHuaNaviteVolumeControllerPlugin: NSObject, FlutterPlugin {
    private let channel: FlutterMethodChannel?
    private let sessionManager: IosAudioSessionManager
    private let volumeViewController: IosVolumeViewController
    private let eventEmitter: IosVolumeEventEmitter
    private let stateManager: IosVolumeStateManager
    private let observer: IosVolumeObserver
    private let capabilitiesProvider: IosCapabilitiesProvider
    private let methodCallHandler: IosVolumeMethodCallHandler

    override public convenience init() {
        self.init(channel: nil)
    }

    public init(channel: FlutterMethodChannel?) {
        self.channel = channel
        let sessionManager = IosAudioSessionManager()
        let volumeViewController = IosVolumeViewController()
        let eventEmitter = IosVolumeEventEmitter(channel: channel)
        let stateManager = IosVolumeStateManager(
            sessionManager: sessionManager,
            volumeViewController: volumeViewController,
            eventEmitter: eventEmitter
        )
        let observer = IosVolumeObserver(
            sessionManager: sessionManager,
            stateManager: stateManager
        )
        let capabilitiesProvider = IosCapabilitiesProvider()
        let methodCallHandler = IosVolumeMethodCallHandler(
            sessionManager: sessionManager,
            volumeViewController: volumeViewController,
            stateManager: stateManager,
            observer: observer,
            capabilitiesProvider: capabilitiesProvider
        )

        self.sessionManager = sessionManager
        self.volumeViewController = volumeViewController
        self.eventEmitter = eventEmitter
        self.stateManager = stateManager
        self.observer = observer
        self.capabilitiesProvider = capabilitiesProvider
        self.methodCallHandler = methodCallHandler
        super.init()
    }

    public static func register(with registrar: FlutterPluginRegistrar) {
        let channel = FlutterMethodChannel(
            name: "xue_hua_navite_volume_controller",
            binaryMessenger: registrar.messenger()
        )
        let instance = XueHuaNaviteVolumeControllerPlugin(channel: channel)
        registrar.addMethodCallDelegate(instance, channel: channel)
    }

    deinit {
        observer.stop()
        volumeViewController.removeVolumeView()
    }

    public func handle(_ call: FlutterMethodCall, result: @escaping FlutterResult) {
        methodCallHandler.handle(call, result: result)
    }
}
