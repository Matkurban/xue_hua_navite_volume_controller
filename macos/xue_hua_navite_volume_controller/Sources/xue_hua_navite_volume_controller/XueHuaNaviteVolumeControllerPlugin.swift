import Cocoa
import FlutterMacOS

/// Native macOS implementation of `xue_hua_navite_volume_controller`.
public class XueHuaNaviteVolumeControllerPlugin: NSObject, FlutterPlugin {
    private let channel: FlutterMethodChannel?
    private let deviceQuery: CoreAudioDeviceQuery
    private let eventEmitter: MacVolumeEventEmitter
    private let volumeController: CoreAudioVolumeController
    private let propertyObserver: CoreAudioPropertyObserver
    private let capabilitiesProvider: MacCapabilitiesProvider
    private let methodCallHandler: MacVolumeMethodCallHandler

    override public convenience init() {
        self.init(channel: nil)
    }

    public init(channel: FlutterMethodChannel?) {
        self.channel = channel
        let deviceQuery = CoreAudioDeviceQuery()
        let eventEmitter = MacVolumeEventEmitter(channel: channel)
        let volumeController = CoreAudioVolumeController(
            deviceQuery: deviceQuery,
            eventEmitter: eventEmitter
        )
        let propertyObserver = CoreAudioPropertyObserver(
            deviceQuery: deviceQuery,
            volumeController: volumeController,
            eventEmitter: eventEmitter
        )
        let capabilitiesProvider = MacCapabilitiesProvider()
        let methodCallHandler = MacVolumeMethodCallHandler(
            deviceQuery: deviceQuery,
            volumeController: volumeController,
            propertyObserver: propertyObserver,
            eventEmitter: eventEmitter,
            capabilitiesProvider: capabilitiesProvider
        )

        self.deviceQuery = deviceQuery
        self.eventEmitter = eventEmitter
        self.volumeController = volumeController
        self.propertyObserver = propertyObserver
        self.capabilitiesProvider = capabilitiesProvider
        self.methodCallHandler = methodCallHandler
        super.init()
    }

    public static func register(with registrar: FlutterPluginRegistrar) {
        let channel = FlutterMethodChannel(
            name: "xue_hua_navite_volume_controller",
            binaryMessenger: registrar.messenger
        )
        let instance = XueHuaNaviteVolumeControllerPlugin(channel: channel)
        registrar.addMethodCallDelegate(instance, channel: channel)
    }

    deinit {
        propertyObserver.stop()
    }

    public func handle(_ call: FlutterMethodCall, result: @escaping FlutterResult) {
        methodCallHandler.handle(call, result: result)
    }
}
