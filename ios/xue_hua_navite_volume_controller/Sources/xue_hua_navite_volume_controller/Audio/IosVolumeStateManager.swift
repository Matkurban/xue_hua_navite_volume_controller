import Foundation

internal final class IosVolumeStateManager {
    private let sessionManager: IosAudioSessionManager
    private let volumeViewController: IosVolumeViewController
    private let eventEmitter: IosVolumeEventEmitter

    var showSystemUI: Bool = false
    var defaultStreamName: String = "media"
    var isMutedSoftware: Bool = false
    var preMuteVolume: Double = 0.5
    var lastKnownVolume: Double = 0.5

    init(
        sessionManager: IosAudioSessionManager,
        volumeViewController: IosVolumeViewController,
        eventEmitter: IosVolumeEventEmitter
    ) {
        self.sessionManager = sessionManager
        self.volumeViewController = volumeViewController
        self.eventEmitter = eventEmitter
    }

    func readCurrentVolume() -> Double {
        return sessionManager.readOutputVolume()
    }

    func readIsMuted() -> Bool {
        let vol = readCurrentVolume()
        return isMutedSoftware || vol <= 0.0001
    }

    func listOutputDevices() -> [[String: Any?]] {
        return sessionManager.listOutputDevices(
            currentVolume: readCurrentVolume(),
            isMuted: readIsMuted()
        )
    }

    func buildVolumeStateMap(
        streamName: String,
        overrideVolume: Double? = nil
    ) -> [String: Any?] {
        let vol = VolumeClampHelper.clamp(overrideVolume ?? readCurrentVolume())
        let muted = isMutedSoftware || vol <= 0.0001
        let activeDevice = sessionManager.listOutputDevices(
            currentVolume: vol,
            isMuted: muted
        ).first
        let stepIndex = Int((vol * 16.0).rounded())

        return [
            "volume": vol,
            "isMuted": muted,
            "streamType": streamName,
            "stepIndex": stepIndex,
            "maxSteps": 16,
            "minSteps": 0,
            "ringerMode": muted ? "silent" : "normal",
            "outputDeviceName": (activeDevice?["name"] as? String) ?? "iOS Speaker",
            "outputRoute": (activeDevice?["route"] as? String) ?? "speaker",
            "outputDeviceId": (activeDevice?["id"] as? String) ?? "builtin_speaker",
        ]
    }

    func applyVolume(
        _ target: Double,
        streamName: String,
        showHUD: Bool,
        reason: String
    ) -> [String: Any?] {
        let clamped = VolumeClampHelper.clamp(target)
        let oldVolume = readCurrentVolume()
        if clamped > 0.0001 {
            preMuteVolume = clamped
            isMutedSoftware = false
        } else {
            isMutedSoftware = true
        }
        lastKnownVolume = clamped

        volumeViewController.applySliderVolume(
            clamped,
            showHUD: showHUD,
            globalShowHUD: showSystemUI
        )

        let state = buildVolumeStateMap(streamName: streamName, overrideVolume: clamped)
        eventEmitter.emitVolumeChange(state: state, oldVolume: oldVolume, reason: reason)
        return state
    }

    func applyMute(
        _ muted: Bool,
        streamName: String,
        showHUD: Bool
    ) -> [String: Any?] {
        let current = readCurrentVolume()
        if muted {
            if current > 0.0001 {
                preMuteVolume = current
            }
            isMutedSoftware = true
            return applyVolume(0.0, streamName: streamName, showHUD: showHUD, reason: "muteChange")
        } else {
            isMutedSoftware = false
            let restored = preMuteVolume > 0.0001 ? preMuteVolume : 0.5
            return applyVolume(restored, streamName: streamName, showHUD: showHUD, reason: "muteChange")
        }
    }

    func handleObservedVolumeChange(newVolume: Double, oldVolume: Double?) {
        let resolvedOld = oldVolume ?? lastKnownVolume
        if abs(newVolume - lastKnownVolume) > 0.001 {
            lastKnownVolume = newVolume
            if newVolume > 0.0001 {
                isMutedSoftware = false
                preMuteVolume = newVolume
            }
            let state = buildVolumeStateMap(
                streamName: defaultStreamName,
                overrideVolume: newVolume
            )
            eventEmitter.emitVolumeChange(state: state, oldVolume: resolvedOld, reason: "system")
        }
    }

    func handleObservedRouteChange() {
        let state = buildVolumeStateMap(streamName: defaultStreamName)
        eventEmitter.emitVolumeChange(
            state: state,
            oldVolume: lastKnownVolume,
            reason: "routeChange"
        )
    }
}
