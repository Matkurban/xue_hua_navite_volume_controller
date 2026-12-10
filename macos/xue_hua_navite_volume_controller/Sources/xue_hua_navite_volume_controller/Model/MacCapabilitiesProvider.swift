import Foundation

internal final class MacCapabilitiesProvider {
    func buildCapabilitiesMap() -> [String: Any?] {
        return [
            "platform": "macos",
            "supportsSystemVolumeControl": true,
            "supportsMuteControl": true,
            "supportsVolumeChangeListening": true,
            "supportsHardwareButtonInterception": false,
            "supportsSystemUIControl": false,
            "supportsMultipleStreamTypes": false,
            "supportsRingerMode": false,
            "supportsAudioDeviceListing": true,
            "supportsDeviceSelection": true,
            "supportsAppVolumeControl": false,
            "supportedStreams": ["media"],
            "audioBackend": "macOS CoreAudio (AudioObjectProperty)",
            "platformNotes": [
                "Controls macOS hardware master volume via CoreAudio kAudioHardwareServiceDeviceProperty_VirtualMainVolume with per-channel fallback.",
                "Supports enumerating and switching the system default output audio device.",
                "Automatically falls back to software zero-volume mute on HDMI/DisplayPort devices that lack a hardware mute register.",
            ],
        ]
    }
}
