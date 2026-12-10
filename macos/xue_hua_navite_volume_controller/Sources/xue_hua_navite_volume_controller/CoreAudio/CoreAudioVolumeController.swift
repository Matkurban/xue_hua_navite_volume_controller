import AudioToolbox
import CoreAudio
import Foundation

internal final class CoreAudioVolumeController {
    private let deviceQuery: CoreAudioDeviceQuery
    private let eventEmitter: MacVolumeEventEmitter

    var defaultStreamName: String = "media"
    var preMuteVolume: Double = 0.5
    var softwareMuted: Bool = false
    var lastKnownVolume: Double = 0.5
    var lastKnownMuted: Bool = false

    init(
        deviceQuery: CoreAudioDeviceQuery,
        eventEmitter: MacVolumeEventEmitter
    ) {
        self.deviceQuery = deviceQuery
        self.eventEmitter = eventEmitter
    }

    func readDeviceVolume(deviceId: AudioDeviceID) -> Double {
        guard deviceId != kAudioObjectUnknown else { return 0.5 }

        var volume = Float32(0.5)
        var size = UInt32(MemoryLayout<Float32>.size)
        var virtualAddress = AudioObjectPropertyAddress(
            mSelector: kAudioHardwareServiceDeviceProperty_VirtualMainVolume,
            mScope: kAudioDevicePropertyScopeOutput,
            mElement: kAudioObjectPropertyElementMain
        )
        if AudioObjectHasProperty(deviceId, &virtualAddress) {
            let status = AudioObjectGetPropertyData(
                deviceId,
                &virtualAddress,
                0,
                nil,
                &size,
                &volume
            )
            if status == noErr {
                return VolumeClampHelper.clamp(Double(volume))
            }
        }

        for channelElement: UInt32 in [kAudioObjectPropertyElementMain, 1, 2] {
            var channelAddress = AudioObjectPropertyAddress(
                mSelector: kAudioDevicePropertyVolumeScalar,
                mScope: kAudioDevicePropertyScopeOutput,
                mElement: channelElement
            )
            if AudioObjectHasProperty(deviceId, &channelAddress) {
                var channelVol = Float32(0.5)
                var channelSize = UInt32(MemoryLayout<Float32>.size)
                if AudioObjectGetPropertyData(
                    deviceId,
                    &channelAddress,
                    0,
                    nil,
                    &channelSize,
                    &channelVol
                ) == noErr {
                    return VolumeClampHelper.clamp(Double(channelVol))
                }
            }
        }

        return softwareMuted ? 0.0 : preMuteVolume
    }

    func readDeviceMuted(deviceId: AudioDeviceID) -> Bool {
        guard deviceId != kAudioObjectUnknown else { return false }

        var muteAddress = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyMute,
            mScope: kAudioDevicePropertyScopeOutput,
            mElement: kAudioObjectPropertyElementMain
        )
        if AudioObjectHasProperty(deviceId, &muteAddress) {
            var muted: UInt32 = 0
            var size = UInt32(MemoryLayout<UInt32>.size)
            if AudioObjectGetPropertyData(
                deviceId,
                &muteAddress,
                0,
                nil,
                &size,
                &muted
            ) == noErr {
                if muted != 0 {
                    return true
                }
            }
        }

        let currentVol = readDeviceVolume(deviceId: deviceId)
        return softwareMuted || currentVol <= 0.0001
    }

    func writeDeviceVolume(
        _ targetVolume: Double,
        streamName: String,
        reason: String
    ) -> [String: Any?] {
        let devId = deviceQuery.getDefaultOutputDeviceID()
        let clamped = VolumeClampHelper.clamp(targetVolume)
        let oldVolume = readDeviceVolume(deviceId: devId)

        if clamped > 0.0001 {
            preMuteVolume = clamped
            softwareMuted = false
            setHardwareMuteRegister(deviceId: devId, muted: false)
        } else {
            softwareMuted = true
        }

        if devId != kAudioObjectUnknown {
            var scalar = Float32(clamped)
            let size = UInt32(MemoryLayout<Float32>.size)

            var virtualAddress = AudioObjectPropertyAddress(
                mSelector: kAudioHardwareServiceDeviceProperty_VirtualMainVolume,
                mScope: kAudioDevicePropertyScopeOutput,
                mElement: kAudioObjectPropertyElementMain
            )
            var wroteVolume = false
            if AudioObjectHasProperty(devId, &virtualAddress) {
                var settable: DarwinBoolean = false
                if AudioObjectIsPropertySettable(devId, &virtualAddress, &settable) == noErr,
                   settable.boolValue,
                   AudioObjectSetPropertyData(devId, &virtualAddress, 0, nil, size, &scalar) == noErr {
                    wroteVolume = true
                }
            }

            if !wroteVolume {
                for channelElement: UInt32 in [kAudioObjectPropertyElementMain, 1, 2] {
                    var channelAddress = AudioObjectPropertyAddress(
                        mSelector: kAudioDevicePropertyVolumeScalar,
                        mScope: kAudioDevicePropertyScopeOutput,
                        mElement: channelElement
                    )
                    if AudioObjectHasProperty(devId, &channelAddress) {
                        var settable: DarwinBoolean = false
                        if AudioObjectIsPropertySettable(devId, &channelAddress, &settable) == noErr,
                           settable.boolValue {
                            _ = AudioObjectSetPropertyData(
                                devId,
                                &channelAddress,
                                0,
                                nil,
                                size,
                                &scalar
                            )
                        }
                    }
                }
            }
        }

        let state = buildVolumeStateMap(streamName: streamName)
        eventEmitter.emitVolumeChange(state: state, oldVolume: oldVolume, reason: reason)
        return state
    }

    func writeDeviceMute(_ muted: Bool, streamName: String) -> [String: Any?] {
        let devId = deviceQuery.getDefaultOutputDeviceID()
        let oldVolume = readDeviceVolume(deviceId: devId)
        if muted, oldVolume > 0.0001 {
            preMuteVolume = oldVolume
        }

        softwareMuted = muted
        let hardwareMuteSucceeded = setHardwareMuteRegister(deviceId: devId, muted: muted)
        if !hardwareMuteSucceeded {
            let fallbackVolume = muted ? 0.0 : (preMuteVolume > 0.0001 ? preMuteVolume : 0.5)
            return writeDeviceVolume(fallbackVolume, streamName: streamName, reason: "muteChange")
        } else if !muted, readDeviceVolume(deviceId: devId) <= 0.0001 {
            let restored = preMuteVolume > 0.0001 ? preMuteVolume : 0.5
            return writeDeviceVolume(restored, streamName: streamName, reason: "muteChange")
        }

        let state = buildVolumeStateMap(streamName: streamName)
        eventEmitter.emitVolumeChange(state: state, oldVolume: oldVolume, reason: "muteChange")
        return state
    }

    func listOutputDevices() -> [[String: Any?]] {
        let defaultId = deviceQuery.getDefaultOutputDeviceID()
        let deviceIds = deviceQuery.listOutputDeviceIDs()
        var results: [[String: Any?]] = []
        for devId in deviceIds {
            results.append([
                "id": String(devId),
                "name": deviceQuery.readDeviceName(deviceId: devId),
                "route": deviceQuery.readDeviceRoute(deviceId: devId),
                "isDefault": devId == defaultId,
                "isOutput": true,
                "isInput": deviceQuery.hasInputStreams(deviceId: devId),
                "volume": readDeviceVolume(deviceId: devId),
                "isMuted": readDeviceMuted(deviceId: devId),
            ])
        }
        return results
    }

    func buildVolumeStateMap(streamName: String) -> [String: Any?] {
        let devId = deviceQuery.getDefaultOutputDeviceID()
        let vol = readDeviceVolume(deviceId: devId)
        let muted = readDeviceMuted(deviceId: devId)
        let devName = devId != kAudioObjectUnknown
            ? deviceQuery.readDeviceName(deviceId: devId)
            : "Mac Built-in Output"
        let devRoute = devId != kAudioObjectUnknown
            ? deviceQuery.readDeviceRoute(deviceId: devId)
            : "speaker"

        lastKnownVolume = vol
        lastKnownMuted = muted
        if !muted, vol > 0.0001 {
            preMuteVolume = vol
        }

        return [
            "volume": vol,
            "isMuted": muted,
            "streamType": streamName,
            "stepIndex": Int((vol * 16.0).rounded()),
            "maxSteps": 16,
            "minSteps": 0,
            "ringerMode": muted ? "silent" : "normal",
            "outputDeviceName": devName,
            "outputRoute": devRoute,
            "outputDeviceId": String(devId),
        ]
    }

    @discardableResult
    private func setHardwareMuteRegister(deviceId: AudioDeviceID, muted: Bool) -> Bool {
        guard deviceId != kAudioObjectUnknown else { return false }
        var muteAddress = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyMute,
            mScope: kAudioDevicePropertyScopeOutput,
            mElement: kAudioObjectPropertyElementMain
        )
        if AudioObjectHasProperty(deviceId, &muteAddress) {
            var settable: DarwinBoolean = false
            if AudioObjectIsPropertySettable(deviceId, &muteAddress, &settable) == noErr,
               settable.boolValue {
                var value: UInt32 = muted ? 1 : 0
                let size = UInt32(MemoryLayout<UInt32>.size)
                return AudioObjectSetPropertyData(
                    deviceId,
                    &muteAddress,
                    0,
                    nil,
                    size,
                    &value
                ) == noErr
            }
        }
        return false
    }
}
