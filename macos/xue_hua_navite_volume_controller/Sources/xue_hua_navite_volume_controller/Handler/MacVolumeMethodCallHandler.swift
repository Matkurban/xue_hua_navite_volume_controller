import FlutterMacOS
import Foundation

internal final class MacVolumeMethodCallHandler {
    private let deviceQuery: CoreAudioDeviceQuery
    private let volumeController: CoreAudioVolumeController
    private let propertyObserver: CoreAudioPropertyObserver
    private let eventEmitter: MacVolumeEventEmitter
    private let capabilitiesProvider: MacCapabilitiesProvider

    init(
        deviceQuery: CoreAudioDeviceQuery,
        volumeController: CoreAudioVolumeController,
        propertyObserver: CoreAudioPropertyObserver,
        eventEmitter: MacVolumeEventEmitter,
        capabilitiesProvider: MacCapabilitiesProvider
    ) {
        self.deviceQuery = deviceQuery
        self.volumeController = volumeController
        self.propertyObserver = propertyObserver
        self.eventEmitter = eventEmitter
        self.capabilitiesProvider = capabilitiesProvider
    }

    func handle(_ call: FlutterMethodCall, result: @escaping FlutterResult) {
        let args = call.arguments as? [String: Any]

        switch call.method {
        case "initialize":
            volumeController.defaultStreamName = (args?["defaultStream"] as? String) ?? "media"
            let listenToVolumeChanges = (args?["listenToVolumeChanges"] as? Bool) ?? true
            if listenToVolumeChanges {
                propertyObserver.start()
            } else {
                propertyObserver.stop()
            }
            result(
                volumeController.buildVolumeStateMap(
                    streamName: volumeController.defaultStreamName
                )
            )

        case "getCapabilities":
            result(capabilitiesProvider.buildCapabilitiesMap())

        case "getVolumeState":
            let streamName = (args?["streamType"] as? String) ?? volumeController.defaultStreamName
            result(volumeController.buildVolumeStateMap(streamName: streamName))

        case "getVolume":
            let devId = deviceQuery.getDefaultOutputDeviceID()
            result(volumeController.readDeviceVolume(deviceId: devId))

        case "setVolume":
            let streamName = (args?["streamType"] as? String) ?? volumeController.defaultStreamName
            let target = VolumeClampHelper.clamp(
                (args?["volume"] as? NSNumber)?.doubleValue ?? 0.5
            )
            result(
                volumeController.writeDeviceVolume(
                    target,
                    streamName: streamName,
                    reason: "programmatic"
                )
            )

        case "adjustVolume":
            let streamName = (args?["streamType"] as? String) ?? volumeController.defaultStreamName
            let delta = VolumeClampHelper.clamp(
                (args?["delta"] as? NSNumber)?.doubleValue ?? 0.0,
                min: -1.0,
                max: 1.0
            )
            let devId = deviceQuery.getDefaultOutputDeviceID()
            let target = VolumeClampHelper.clamp(
                volumeController.readDeviceVolume(deviceId: devId) + delta
            )
            result(
                volumeController.writeDeviceVolume(
                    target,
                    streamName: streamName,
                    reason: "adjustVolume"
                )
            )

        case "stepVolume":
            let streamName = (args?["streamType"] as? String) ?? volumeController.defaultStreamName
            let direction = (args?["direction"] as? String) ?? "up"
            let devId = deviceQuery.getDefaultOutputDeviceID()
            if direction == "mute" {
                let currentlyMuted = volumeController.readDeviceMuted(deviceId: devId)
                result(volumeController.writeDeviceMute(!currentlyMuted, streamName: streamName))
            } else {
                let delta = direction == "up" ? 0.0625 : -0.0625
                let target = VolumeClampHelper.clamp(
                    volumeController.readDeviceVolume(deviceId: devId) + delta
                )
                result(
                    volumeController.writeDeviceVolume(
                        target,
                        streamName: streamName,
                        reason: "stepVolume"
                    )
                )
            }

        case "getAllStreamVolumes":
            let devId = deviceQuery.getDefaultOutputDeviceID()
            result(["media": volumeController.readDeviceVolume(deviceId: devId)])

        case "isMuted":
            let devId = deviceQuery.getDefaultOutputDeviceID()
            result(volumeController.readDeviceMuted(deviceId: devId))

        case "setMute":
            let streamName = (args?["streamType"] as? String) ?? volumeController.defaultStreamName
            let muted = (args?["muted"] as? Bool) ?? false
            result(volumeController.writeDeviceMute(muted, streamName: streamName))

        case "toggleMute":
            let streamName = (args?["streamType"] as? String) ?? volumeController.defaultStreamName
            let devId = deviceQuery.getDefaultOutputDeviceID()
            let currentlyMuted = volumeController.readDeviceMuted(deviceId: devId)
            result(volumeController.writeDeviceMute(!currentlyMuted, streamName: streamName))

        case "getRingerMode":
            let devId = deviceQuery.getDefaultOutputDeviceID()
            result(volumeController.readDeviceMuted(deviceId: devId) ? "silent" : "normal")

        case "setRingerMode":
            let mode = (args?["ringerMode"] as? String) ?? "normal"
            if mode == "silent" || mode == "vibrate" {
                _ = volumeController.writeDeviceMute(
                    true,
                    streamName: volumeController.defaultStreamName
                )
                result("silent")
            } else {
                _ = volumeController.writeDeviceMute(
                    false,
                    streamName: volumeController.defaultStreamName
                )
                result("normal")
            }

        case "hasDoNotDisturbAccess":
            result(true)

        case "requestDoNotDisturbAccess":
            result(true)

        case "setShowSystemUI":
            result(nil)

        case "setInterceptHardwareButtons":
            result(nil)

        case "getOutputDevices":
            result(volumeController.listOutputDevices())

        case "getCurrentOutputDevice":
            let devices = volumeController.listOutputDevices()
            result(devices.first(where: { ($0["isDefault"] as? Bool) == true }) ?? devices.first)

        case "setOutputDevice":
            let deviceIdStr = (args?["deviceId"] as? String) ?? ""
            let oldVol = volumeController.lastKnownVolume
            if deviceQuery.setDefaultOutputDevice(deviceIdStr) {
                propertyObserver.rebindDevicePropertyListeners()
                let state = volumeController.buildVolumeStateMap(
                    streamName: volumeController.defaultStreamName
                )
                eventEmitter.emitVolumeChange(
                    state: state,
                    oldVolume: oldVol,
                    reason: "routeChange"
                )
                result(true)
            } else {
                result(false)
            }

        case "getAppVolume":
            let devId = deviceQuery.getDefaultOutputDeviceID()
            result(volumeController.readDeviceVolume(deviceId: devId))

        case "setAppVolume":
            let target = VolumeClampHelper.clamp(
                (args?["volume"] as? NSNumber)?.doubleValue ?? 1.0
            )
            _ = volumeController.writeDeviceVolume(
                target,
                streamName: volumeController.defaultStreamName,
                reason: "appVolume"
            )
            let devId = deviceQuery.getDefaultOutputDeviceID()
            result(volumeController.readDeviceVolume(deviceId: devId))

        case "dispose":
            propertyObserver.stop()
            result(nil)

        default:
            result(FlutterMethodNotImplemented)
        }
    }
}
