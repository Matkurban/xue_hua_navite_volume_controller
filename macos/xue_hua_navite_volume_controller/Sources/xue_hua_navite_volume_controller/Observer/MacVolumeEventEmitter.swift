import FlutterMacOS
import Foundation

internal final class MacVolumeEventEmitter {
    private weak var channel: FlutterMethodChannel?

    init(channel: FlutterMethodChannel?) {
        self.channel = channel
    }

    func emitVolumeChange(
        state: [String: Any?],
        oldVolume: Double?,
        reason: String
    ) {
        let payload: [String: Any] = [
            "state": state,
            "oldVolume": oldVolume as Any,
            "reason": reason,
            "timestamp": Int64(Date().timeIntervalSince1970 * 1000.0),
        ]
        if Thread.isMainThread {
            channel?.invokeMethod("onVolumeChanged", arguments: payload)
        } else {
            DispatchQueue.main.async { [weak self] in
                self?.channel?.invokeMethod("onVolumeChanged", arguments: payload)
            }
        }
    }
}
