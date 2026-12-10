import Flutter
import Foundation

internal final class IosVolumeMethodCallHandler {
    private let sessionManager: IosAudioSessionManager
    private let volumeViewController: IosVolumeViewController
    private let stateManager: IosVolumeStateManager
    private let observer: IosVolumeObserver
    private let capabilitiesProvider: IosCapabilitiesProvider

    init(
        sessionManager: IosAudioSessionManager,
        volumeViewController: IosVolumeViewController,
        stateManager: IosVolumeStateManager,
        observer: IosVolumeObserver,
        capabilitiesProvider: IosCapabilitiesProvider
    ) {
        self.sessionManager = sessionManager
        self.volumeViewController = volumeViewController
        self.stateManager = stateManager
        self.observer = observer
        self.capabilitiesProvider = capabilitiesProvider
    }

    func handle(_ call: FlutterMethodCall, result: @escaping FlutterResult) {
        let args = call.arguments as? [String: Any]

        switch call.method {
        case "initialize":
            stateManager.defaultStreamName = (args?["defaultStream"] as? String) ?? "media"
            stateManager.showSystemUI = (args?["showSystemUI"] as? Bool) ?? false
            let listenToVolumeChanges = (args?["listenToVolumeChanges"] as? Bool) ?? true

            sessionManager.configureAudioSession()
            volumeViewController.ensureConfigured(showHUD: stateManager.showSystemUI)
            if listenToVolumeChanges {
                observer.start()
            } else {
                observer.stop()
            }
            result(stateManager.buildVolumeStateMap(streamName: stateManager.defaultStreamName))

        case "getCapabilities":
            result(capabilitiesProvider.buildCapabilitiesMap())

        case "getVolumeState":
            let streamName = (args?["streamType"] as? String) ?? stateManager.defaultStreamName
            result(stateManager.buildVolumeStateMap(streamName: streamName))

        case "getVolume":
            result(stateManager.readCurrentVolume())

        case "setVolume":
            let streamName = (args?["streamType"] as? String) ?? stateManager.defaultStreamName
            let target = VolumeClampHelper.clamp(
                (args?["volume"] as? NSNumber)?.doubleValue ?? 0.5
            )
            let showUi = (args?["showSystemUI"] as? Bool) ?? stateManager.showSystemUI
            let state = stateManager.applyVolume(
                target,
                streamName: streamName,
                showHUD: showUi,
                reason: "programmatic"
            )
            result(state)

        case "adjustVolume":
            let streamName = (args?["streamType"] as? String) ?? stateManager.defaultStreamName
            let delta = VolumeClampHelper.clamp(
                (args?["delta"] as? NSNumber)?.doubleValue ?? 0.0,
                min: -1.0,
                max: 1.0
            )
            let showUi = (args?["showSystemUI"] as? Bool) ?? stateManager.showSystemUI
            let target = VolumeClampHelper.clamp(stateManager.readCurrentVolume() + delta)
            let state = stateManager.applyVolume(
                target,
                streamName: streamName,
                showHUD: showUi,
                reason: "adjustVolume"
            )
            result(state)

        case "stepVolume":
            let streamName = (args?["streamType"] as? String) ?? stateManager.defaultStreamName
            let direction = (args?["direction"] as? String) ?? "up"
            let showUi = (args?["showSystemUI"] as? Bool) ?? stateManager.showSystemUI
            if direction == "mute" {
                let state = stateManager.applyMute(
                    !stateManager.readIsMuted(),
                    streamName: streamName,
                    showHUD: showUi
                )
                result(state)
            } else {
                let stepDelta = direction == "up" ? 0.0625 : -0.0625
                let target = VolumeClampHelper.clamp(stateManager.readCurrentVolume() + stepDelta)
                let state = stateManager.applyVolume(
                    target,
                    streamName: streamName,
                    showHUD: showUi,
                    reason: "stepVolume"
                )
                result(state)
            }

        case "getAllStreamVolumes":
            result(["media": stateManager.readCurrentVolume()])

        case "isMuted":
            result(stateManager.readIsMuted())

        case "setMute":
            let streamName = (args?["streamType"] as? String) ?? stateManager.defaultStreamName
            let muted = (args?["muted"] as? Bool) ?? false
            let showUi = (args?["showSystemUI"] as? Bool) ?? stateManager.showSystemUI
            result(stateManager.applyMute(muted, streamName: streamName, showHUD: showUi))

        case "toggleMute":
            let streamName = (args?["streamType"] as? String) ?? stateManager.defaultStreamName
            let showUi = (args?["showSystemUI"] as? Bool) ?? stateManager.showSystemUI
            result(
                stateManager.applyMute(
                    !stateManager.readIsMuted(),
                    streamName: streamName,
                    showHUD: showUi
                )
            )

        case "getRingerMode":
            result(stateManager.readIsMuted() ? "silent" : "normal")

        case "setRingerMode":
            let mode = (args?["ringerMode"] as? String) ?? "normal"
            if mode == "silent" || mode == "vibrate" {
                _ = stateManager.applyMute(
                    true,
                    streamName: stateManager.defaultStreamName,
                    showHUD: stateManager.showSystemUI
                )
                result("silent")
            } else {
                _ = stateManager.applyMute(
                    false,
                    streamName: stateManager.defaultStreamName,
                    showHUD: stateManager.showSystemUI
                )
                result("normal")
            }

        case "hasDoNotDisturbAccess":
            result(true)

        case "requestDoNotDisturbAccess":
            result(true)

        case "setShowSystemUI":
            stateManager.showSystemUI = (args?["showSystemUI"] as? Bool) ?? false
            volumeViewController.ensureConfigured(showHUD: stateManager.showSystemUI)
            result(nil)

        case "setInterceptHardwareButtons":
            result(nil)

        case "getOutputDevices":
            result(stateManager.listOutputDevices())

        case "getCurrentOutputDevice":
            result(stateManager.listOutputDevices().first)

        case "setOutputDevice":
            result(false)

        case "getAppVolume":
            result(stateManager.readCurrentVolume())

        case "setAppVolume":
            let target = VolumeClampHelper.clamp(
                (args?["volume"] as? NSNumber)?.doubleValue ?? 1.0
            )
            _ = stateManager.applyVolume(
                target,
                streamName: stateManager.defaultStreamName,
                showHUD: false,
                reason: "appVolume"
            )
            result(stateManager.readCurrentVolume())

        case "dispose":
            observer.stop()
            volumeViewController.removeVolumeView()
            result(nil)

        default:
            result(FlutterMethodNotImplemented)
        }
    }
}
