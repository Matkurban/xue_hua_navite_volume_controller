import CoreAudio
import Foundation

internal final class CoreAudioDeviceQuery {
    func getDefaultOutputDeviceID() -> AudioDeviceID {
        var deviceId = AudioDeviceID(kAudioObjectUnknown)
        var size = UInt32(MemoryLayout<AudioDeviceID>.size)
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDefaultOutputDevice,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        let status = AudioObjectGetPropertyData(
            AudioObjectID(kAudioObjectSystemObject),
            &address,
            0,
            nil,
            &size,
            &deviceId
        )
        return status == noErr ? deviceId : AudioDeviceID(kAudioObjectUnknown)
    }

    func hasOutputStreams(deviceId: AudioDeviceID) -> Bool {
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyStreams,
            mScope: kAudioDevicePropertyScopeOutput,
            mElement: kAudioObjectPropertyElementMain
        )
        var size: UInt32 = 0
        if AudioObjectGetPropertyDataSize(deviceId, &address, 0, nil, &size) == noErr {
            return size > 0
        }
        return false
    }

    func hasInputStreams(deviceId: AudioDeviceID) -> Bool {
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyStreams,
            mScope: kAudioDevicePropertyScopeInput,
            mElement: kAudioObjectPropertyElementMain
        )
        var size: UInt32 = 0
        if AudioObjectGetPropertyDataSize(deviceId, &address, 0, nil, &size) == noErr {
            return size > 0
        }
        return false
    }

    func readDeviceName(deviceId: AudioDeviceID) -> String {
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioObjectPropertyName,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        var unmanagedName: Unmanaged<CFString>?
        var size = UInt32(MemoryLayout<Unmanaged<CFString>?>.size)
        let status = AudioObjectGetPropertyData(
            deviceId,
            &address,
            0,
            nil,
            &size,
            &unmanagedName
        )
        if status == noErr, let cfName = unmanagedName?.takeRetainedValue() {
            return cfName as String
        }
        return "macOS Audio Output"
    }

    func readDeviceRoute(deviceId: AudioDeviceID) -> String {
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyTransportType,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        var transportType: UInt32 = 0
        var size = UInt32(MemoryLayout<UInt32>.size)
        if AudioObjectGetPropertyData(deviceId, &address, 0, nil, &size, &transportType) == noErr {
            switch transportType {
            case kAudioDeviceTransportTypeBuiltIn:
                let lowerName = readDeviceName(deviceId: deviceId).lowercased()
                return (lowerName.contains("headphone") || lowerName.contains("headset"))
                    ? "wiredHeadset"
                    : "speaker"
            case kAudioDeviceTransportTypeBluetooth, kAudioDeviceTransportTypeBluetoothLE:
                return "bluetooth"
            case kAudioDeviceTransportTypeUSB:
                return "usb"
            case kAudioDeviceTransportTypeAirPlay:
                return "airPlay"
            case kAudioDeviceTransportTypeHDMI, kAudioDeviceTransportTypeDisplayPort:
                return "hdmi"
            default:
                return "speaker"
            }
        }
        return "speaker"
    }

    func listOutputDeviceIDs() -> [AudioDeviceID] {
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDevices,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        var size: UInt32 = 0
        guard AudioObjectGetPropertyDataSize(
            AudioObjectID(kAudioObjectSystemObject),
            &address,
            0,
            nil,
            &size
        ) == noErr, size > 0 else {
            return []
        }

        let count = Int(size) / MemoryLayout<AudioDeviceID>.size
        var deviceIds = [AudioDeviceID](repeating: 0, count: count)
        guard AudioObjectGetPropertyData(
            AudioObjectID(kAudioObjectSystemObject),
            &address,
            0,
            nil,
            &size,
            &deviceIds
        ) == noErr else {
            return []
        }
        return deviceIds.filter { hasOutputStreams(deviceId: $0) }
    }

    func setDefaultOutputDevice(_ deviceIdStr: String) -> Bool {
        guard let targetId = UInt32(deviceIdStr), targetId != kAudioObjectUnknown else {
            return false
        }
        var address = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDefaultOutputDevice,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        var devId = AudioDeviceID(targetId)
        let size = UInt32(MemoryLayout<AudioDeviceID>.size)
        let status = AudioObjectSetPropertyData(
            AudioObjectID(kAudioObjectSystemObject),
            &address,
            0,
            nil,
            size,
            &devId
        )
        return status == noErr
    }
}
