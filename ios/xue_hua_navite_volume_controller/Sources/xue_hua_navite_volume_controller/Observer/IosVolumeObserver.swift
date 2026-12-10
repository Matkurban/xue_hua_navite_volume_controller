import AVFoundation
import Foundation

internal final class IosVolumeObserver {
    private let sessionManager: IosAudioSessionManager
    private let stateManager: IosVolumeStateManager

    private var outputVolumeObservation: NSKeyValueObservation?
    private var routeChangeObserver: NSObjectProtocol?
    private var isObserving: Bool = false

    init(
        sessionManager: IosAudioSessionManager,
        stateManager: IosVolumeStateManager
    ) {
        self.sessionManager = sessionManager
        self.stateManager = stateManager
    }

    deinit {
        stop()
    }

    func start() {
        if isObserving {
            return
        }
        isObserving = true
        sessionManager.configureAudioSession()

        let session = AVAudioSession.sharedInstance()
        stateManager.lastKnownVolume = VolumeClampHelper.clamp(Double(session.outputVolume))

        outputVolumeObservation = session.observe(\.outputVolume, options: [.new, .old]) {
            [weak self] audioSession, change in
            let newVol = VolumeClampHelper.clamp(Double(audioSession.outputVolume))
            let oldVol = change.oldValue.map { VolumeClampHelper.clamp(Double($0)) }
            DispatchQueue.main.async { [weak self] in
                self?.stateManager.handleObservedVolumeChange(
                    newVolume: newVol,
                    oldVolume: oldVol
                )
            }
        }

        routeChangeObserver = NotificationCenter.default.addObserver(
            forName: AVAudioSession.routeChangeNotification,
            object: nil,
            queue: .main
        ) { [weak self] _ in
            self?.stateManager.handleObservedRouteChange()
        }
    }

    func stop() {
        outputVolumeObservation?.invalidate()
        outputVolumeObservation = nil
        if let observer = routeChangeObserver {
            NotificationCenter.default.removeObserver(observer)
            routeChangeObserver = nil
        }
        isObserving = false
    }
}
