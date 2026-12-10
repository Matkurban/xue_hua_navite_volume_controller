import Foundation

internal final class IosCapabilitiesProvider {
    func buildCapabilitiesMap() -> [String: Any?] {
        return [
            "platform": "ios",
            "supportsSystemVolumeControl": true,
            "supportsMuteControl": true,
            "supportsVolumeChangeListening": true,
            "supportsHardwareButtonInterception": false,
            "supportsSystemUIControl": true,
            "supportsMultipleStreamTypes": false,
            "supportsRingerMode": false,
            "supportsAudioDeviceListing": true,
            "supportsDeviceSelection": false,
            "supportsAppVolumeControl": false,
            "supportedStreams": ["media"],
            "audioBackend": "AVAudioSession + MPVolumeView",
            "platformNotes": [
                "iOS unifies output volume through AVAudioSession and MPVolumeView (16 hardware steps).",
                "Physical Ring/Silent switch state cannot be toggled programmatically on iOS; setMute uses zero-volume with pre-mute restoration.",
                "Note: iOS Simulator does not emulate MPVolumeView hardware slider changes; test programmatic volume changes on a physical iOS device.",
            ],
        ]
    }
}
