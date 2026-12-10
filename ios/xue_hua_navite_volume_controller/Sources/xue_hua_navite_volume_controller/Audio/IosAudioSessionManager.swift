import AVFoundation
import Foundation

internal final class IosAudioSessionManager {
    func configureAudioSession() {
        let session = AVAudioSession.sharedInstance()
        do {
            if session.category == .soloAmbient || session.category == .ambient {
                try session.setCategory(.ambient, options: [.mixWithOthers])
            }
            try session.setActive(true, options: [])
        } catch {
            // Non-fatal: AVAudioSession may already be managed by another audio plugin
        }
    }

    func readOutputVolume() -> Double {
        return VolumeClampHelper.clamp(Double(AVAudioSession.sharedInstance().outputVolume))
    }

    func listOutputDevices(currentVolume: Double, isMuted: Bool) -> [[String: Any?]] {
        let outputs = AVAudioSession.sharedInstance().currentRoute.outputs
        if outputs.isEmpty {
            return [
                [
                    "id": "builtin_speaker",
                    "name": "iPhone Speaker",
                    "route": "speaker",
                    "isDefault": true,
                    "isOutput": true,
                    "isInput": false,
                    "volume": currentVolume,
                    "isMuted": isMuted,
                ],
            ]
        }

        var devices: [[String: Any?]] = []
        for (index, port) in outputs.enumerated() {
            devices.append([
                "id": port.uid,
                "name": port.portName,
                "route": classifyPortRoute(port.portType),
                "isDefault": index == 0,
                "isOutput": true,
                "isInput": false,
                "volume": currentVolume,
                "isMuted": isMuted,
            ])
        }
        return devices
    }

    private func classifyPortRoute(_ portType: AVAudioSession.Port) -> String {
        switch portType {
        case .builtInSpeaker:
            return "speaker"
        case .builtInReceiver:
            return "earpiece"
        case .headphones, .headsetMic, .lineOut:
            return "wiredHeadset"
        case .bluetoothA2DP, .bluetoothHFP, .bluetoothLE:
            return "bluetooth"
        case .usbAudio:
            return "usb"
        case .airPlay:
            return "airPlay"
        case .HDMI:
            return "hdmi"
        default:
            return "speaker"
        }
    }
}
