package com.kurban.xue_hua_navite_volume_controller.observer

import android.content.Context
import android.content.IntentFilter
import android.media.AudioManager
import android.os.Build
import android.provider.Settings
import com.kurban.xue_hua_navite_volume_controller.audio.AndroidAudioController
import com.kurban.xue_hua_navite_volume_controller.audio.AndroidStreamMapper
import kotlin.math.abs

internal class VolumeObservationManager(
    private val streamMapper: AndroidStreamMapper,
    private val audioController: AndroidAudioController,
    private val eventEmitter: VolumeEventEmitter
) {

    private var applicationContext: Context? = null
    private var audioManager: AudioManager? = null
    private var isListening: Boolean = false

    private var volumeBroadcastReceiver: VolumeBroadcastReceiver? = null
    private var settingsContentObserver: VolumeSettingsObserver? = null
    private var audioDeviceCallback: AudioRouteDeviceCallback? = null

    fun attach(context: Context, audioManager: AudioManager?) {
        this.applicationContext = context
        this.audioManager = audioManager
    }

    fun detach() {
        stop()
        this.applicationContext = null
        this.audioManager = null
    }

    fun start() {
        if (isListening) return
        val ctx = applicationContext ?: return
        isListening = true

        val receiver = VolumeBroadcastReceiver(
            onVolumeBroadcast = { streamInt -> handleStreamVolumeOrMuteChange(streamInt) },
            onRingerModeBroadcast = { handleRingerModeChange() }
        )
        val filter = IntentFilter().apply {
            addAction(ACTION_VOLUME_CHANGED)
            addAction(AudioManager.RINGER_MODE_CHANGED_ACTION)
        }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            ctx.registerReceiver(receiver, filter, Context.RECEIVER_EXPORTED)
        } else {
            ctx.registerReceiver(receiver, filter)
        }
        volumeBroadcastReceiver = receiver

        val mainHandler = eventEmitter.getMainHandler()
        val observer = VolumeSettingsObserver(mainHandler) {
            handleSettingsVolumeOrMuteChange()
        }
        ctx.contentResolver.registerContentObserver(
            Settings.System.CONTENT_URI,
            true,
            observer
        )
        settingsContentObserver = observer

        val am = audioManager
        if (am != null) {
            val callback = AudioRouteDeviceCallback {
                val streamName = audioController.defaultStreamName
                val prevVol = audioController.getLastObservedVolume(streamName)
                val state = audioController.buildVolumeStateMap(streamName)
                eventEmitter.emitVolumeChange(state, prevVol, "routeChange")
            }
            am.registerAudioDeviceCallback(callback, mainHandler)
            audioDeviceCallback = callback
        }
    }

    fun stop() {
        val ctx = applicationContext
        volumeBroadcastReceiver?.let {
            try {
                ctx?.unregisterReceiver(it)
            } catch (_: Throwable) {
            }
        }
        volumeBroadcastReceiver = null

        settingsContentObserver?.let {
            try {
                ctx?.contentResolver?.unregisterContentObserver(it)
            } catch (_: Throwable) {
            }
        }
        settingsContentObserver = null

        audioDeviceCallback?.let {
            try {
                audioManager?.unregisterAudioDeviceCallback(it)
            } catch (_: Throwable) {
            }
        }
        audioDeviceCallback = null
        isListening = false
    }

    private fun handleStreamVolumeOrMuteChange(streamInt: Int) {
        val streamName = streamMapper.reverseMapStreamType(streamInt)
        val prevVol = audioController.getLastObservedVolume(streamName)
        val prevMuted = audioController.getLastObservedMuted(streamName)
        val currentState = audioController.buildVolumeStateMap(streamName)
        val currentVol = currentState["volume"] as? Double ?: 0.0
        val currentMuted = currentState["isMuted"] as? Boolean ?: false

        val volumeChanged = prevVol == null || abs(currentVol - prevVol) > 0.0001
        val muteChanged = prevMuted == null || currentMuted != prevMuted
        if (volumeChanged || muteChanged) {
            eventEmitter.emitVolumeChange(currentState, prevVol, "system")
        }
    }

    private fun handleRingerModeChange() {
        val streamName = audioController.defaultStreamName
        val prevVol = audioController.getLastObservedVolume(streamName)
        val currentState = audioController.buildVolumeStateMap(streamName)
        eventEmitter.emitVolumeChange(currentState, prevVol, "ringerModeChange")
    }

    private fun handleSettingsVolumeOrMuteChange() {
        val streamName = audioController.defaultStreamName
        val prevVol = audioController.getLastObservedVolume(streamName)
        val prevMuted = audioController.getLastObservedMuted(streamName)
        val currentState = audioController.buildVolumeStateMap(streamName)
        val currentVol = currentState["volume"] as? Double ?: 0.0
        val currentMuted = currentState["isMuted"] as? Boolean ?: false

        val volumeChanged = prevVol == null || abs(currentVol - prevVol) > 0.001
        val muteChanged = prevMuted == null || currentMuted != prevMuted
        if (volumeChanged || muteChanged) {
            eventEmitter.emitVolumeChange(currentState, prevVol, "systemSettings")
        }
    }
}
