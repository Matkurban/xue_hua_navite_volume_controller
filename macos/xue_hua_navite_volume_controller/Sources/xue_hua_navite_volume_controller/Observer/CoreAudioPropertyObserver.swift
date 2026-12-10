import AudioToolbox
import CoreAudio
import Foundation

internal final class CoreAudioPropertyObserver {
    private let deviceQuery: CoreAudioDeviceQuery
    private let volumeController: CoreAudioVolumeController
    private let eventEmitter: MacVolumeEventEmitter

    private var isObserving: Bool = false
    private var observedDeviceId: AudioDeviceID = kAudioObjectUnknown
    private var defaultDeviceListenerBlock: AudioObjectPropertyListenerBlock?
    private var devicePropertyListenerBlock: AudioObjectPropertyListenerBlock?
    private var registeredDeviceAddresses: [AudioObjectPropertyAddress] = []

    init(
        deviceQuery: CoreAudioDeviceQuery,
        volumeController: CoreAudioVolumeController,
        eventEmitter: MacVolumeEventEmitter
    ) {
        self.deviceQuery = deviceQuery
        self.volumeController = volumeController
        self.eventEmitter = eventEmitter
    }

    deinit {
        stop()
    }

    func start() {
        runOnMain { [weak self] in
            self?.startOnMain()
        }
    }

    func stop() {
        if Thread.isMainThread {
            stopOnMain()
        } else {
            DispatchQueue.main.async { [weak self] in
                self?.stopOnMain()
            }
        }
    }

    func rebindDevicePropertyListeners() {
        runOnMain { [weak self] in
            self?.rebindDevicePropertyListenersOnMain()
        }
    }

    private func runOnMain(_ work: @escaping () -> Void) {
        if Thread.isMainThread {
            work()
        } else {
            DispatchQueue.main.async(execute: work)
        }
    }

    private func startOnMain() {
        if isObserving {
            return
        }
        isObserving = true

        var defaultDevAddress = AudioObjectPropertyAddress(
            mSelector: kAudioHardwarePropertyDefaultOutputDevice,
            mScope: kAudioObjectPropertyScopeGlobal,
            mElement: kAudioObjectPropertyElementMain
        )
        let sysBlock: AudioObjectPropertyListenerBlock = { [weak self] _, _ in
            guard let self = self else { return }
            let oldVol = self.volumeController.lastKnownVolume
            self.rebindDevicePropertyListenersOnMain()
            let state = self.volumeController.buildVolumeStateMap(
                streamName: self.volumeController.defaultStreamName
            )
            self.eventEmitter.emitVolumeChange(
                state: state,
                oldVolume: oldVol,
                reason: "routeChange"
            )
        }
        defaultDeviceListenerBlock = sysBlock
        AudioObjectAddPropertyListenerBlock(
            AudioObjectID(kAudioObjectSystemObject),
            &defaultDevAddress,
            DispatchQueue.main,
            sysBlock
        )

        rebindDevicePropertyListenersOnMain()
    }

    private func rebindDevicePropertyListenersOnMain() {
        unbindDevicePropertyListenersOnMain()
        let devId = deviceQuery.getDefaultOutputDeviceID()
        guard devId != kAudioObjectUnknown else { return }
        observedDeviceId = devId

        let propBlock: AudioObjectPropertyListenerBlock = { [weak self] _, _ in
            guard let self = self else { return }
            let prevVol = self.volumeController.lastKnownVolume
            let prevMuted = self.volumeController.lastKnownMuted
            let state = self.volumeController.buildVolumeStateMap(
                streamName: self.volumeController.defaultStreamName
            )
            let newVol = (state["volume"] as? Double) ?? prevVol
            let newMuted = (state["isMuted"] as? Bool) ?? prevMuted
            if abs(newVol - prevVol) > 0.0005 || newMuted != prevMuted {
                self.eventEmitter.emitVolumeChange(
                    state: state,
                    oldVolume: prevVol,
                    reason: "system"
                )
            }
        }
        devicePropertyListenerBlock = propBlock

        var addressesToRegister: [AudioObjectPropertyAddress] = []

        var virtualVolAddress = AudioObjectPropertyAddress(
            mSelector: kAudioHardwareServiceDeviceProperty_VirtualMainVolume,
            mScope: kAudioDevicePropertyScopeOutput,
            mElement: kAudioObjectPropertyElementMain
        )
        if AudioObjectHasProperty(devId, &virtualVolAddress) {
            addressesToRegister.append(virtualVolAddress)
        } else {
            for channelElement: UInt32 in [kAudioObjectPropertyElementMain, 1, 2] {
                var scalarAddress = AudioObjectPropertyAddress(
                    mSelector: kAudioDevicePropertyVolumeScalar,
                    mScope: kAudioDevicePropertyScopeOutput,
                    mElement: channelElement
                )
                if AudioObjectHasProperty(devId, &scalarAddress) {
                    addressesToRegister.append(scalarAddress)
                }
            }
        }

        var muteAddress = AudioObjectPropertyAddress(
            mSelector: kAudioDevicePropertyMute,
            mScope: kAudioDevicePropertyScopeOutput,
            mElement: kAudioObjectPropertyElementMain
        )
        if AudioObjectHasProperty(devId, &muteAddress) {
            addressesToRegister.append(muteAddress)
        }

        for var address in addressesToRegister {
            let status = AudioObjectAddPropertyListenerBlock(
                devId,
                &address,
                DispatchQueue.main,
                propBlock
            )
            if status == noErr {
                registeredDeviceAddresses.append(address)
            }
        }
    }

    private func unbindDevicePropertyListenersOnMain() {
        if observedDeviceId != kAudioObjectUnknown,
           let propBlock = devicePropertyListenerBlock {
            for var address in registeredDeviceAddresses {
                AudioObjectRemovePropertyListenerBlock(
                    observedDeviceId,
                    &address,
                    DispatchQueue.main,
                    propBlock
                )
            }
        }
        registeredDeviceAddresses.removeAll()
        devicePropertyListenerBlock = nil
        observedDeviceId = kAudioObjectUnknown
    }

    private func stopOnMain() {
        unbindDevicePropertyListenersOnMain()
        if let sysBlock = defaultDeviceListenerBlock {
            var defaultDevAddress = AudioObjectPropertyAddress(
                mSelector: kAudioHardwarePropertyDefaultOutputDevice,
                mScope: kAudioObjectPropertyScopeGlobal,
                mElement: kAudioObjectPropertyElementMain
            )
            AudioObjectRemovePropertyListenerBlock(
                AudioObjectID(kAudioObjectSystemObject),
                &defaultDevAddress,
                DispatchQueue.main,
                sysBlock
            )
            defaultDeviceListenerBlock = nil
        }
        isObserving = false
    }
}
