package com.kurban.xue_hua_navite_volume_controller.audio

import android.app.Activity
import android.app.NotificationManager
import android.content.Context
import android.content.Intent
import android.media.AudioManager
import android.provider.Settings
import com.kurban.xue_hua_navite_volume_controller.device.AndroidAudioDeviceManager
import com.kurban.xue_hua_navite_volume_controller.observer.VolumeEventEmitter
import kotlin.math.roundToInt

internal class AndroidAudioController(
    private val streamMapper: AndroidStreamMapper,
    private val deviceManager: AndroidAudioDeviceManager,
    private val eventEmitter: VolumeEventEmitter
) {

    private var applicationContext: Context? = null
    private var activity: Activity? = null
    private var audioManager: AudioManager? = null
    private var notificationManager: NotificationManager? = null

    var defaultStreamName: String = "media"
    var showSystemUI: Boolean = false

    private val lastObservedVolumes = mutableMapOf<String, Double>()
    private val lastObservedMuted = mutableMapOf<String, Boolean>()
    private val preMuteVolumes = mutableMapOf<String, Double>()

    fun attach(
        context: Context,
        audioManager: AudioManager?,
        notificationManager: NotificationManager?
    ) {
        this.applicationContext = context
        this.audioManager = audioManager
        this.notificationManager = notificationManager
    }

    fun setActivity(activity: Activity?) {
        this.activity = activity
    }

    fun detach() {
        this.applicationContext = null
        this.activity = null
        this.audioManager = null
        this.notificationManager = null
    }

    fun getLastObservedVolume(streamName: String): Double? = lastObservedVolumes[streamName]

    fun getLastObservedMuted(streamName: String): Boolean? = lastObservedMuted[streamName]

    fun readNormalizedVolume(streamType: Int): Double {
        val am = audioManager ?: return 0.5
        val currentStep = try {
            am.getStreamVolume(streamType)
        } catch (_: Throwable) {
            0
        }
        val minStep = streamMapper.getMinStep(am, streamType)
        val maxStep = streamMapper.getMaxStep(am, streamType)
        val span = (maxStep - minStep).coerceAtLeast(1)
        return ((currentStep - minStep).toDouble() / span.toDouble()).coerceIn(0.0, 1.0)
    }

    fun readStreamMuted(streamType: Int): Boolean {
        val am = audioManager ?: return false
        return try {
            am.isStreamMute(streamType) || am.getStreamVolume(streamType) <= 0
        } catch (_: Throwable) {
            false
        }
    }

    fun readAllStreamVolumes(): Map<String, Double> {
        val volumes = mutableMapOf<String, Double>()
        for (stream in streamMapper.allStreamNames) {
            volumes[stream] = readNormalizedVolume(streamMapper.mapStreamType(stream))
        }
        return volumes
    }

    fun readRingerModeWireName(): String {
        val am = audioManager ?: return "unknown"
        return when (am.ringerMode) {
            AudioManager.RINGER_MODE_NORMAL -> "normal"
            AudioManager.RINGER_MODE_VIBRATE -> "vibrate"
            AudioManager.RINGER_MODE_SILENT -> "silent"
            else -> "unknown"
        }
    }

    fun buildVolumeStateMap(streamName: String): Map<String, Any?> {
        val am = audioManager
        val streamType = streamMapper.mapStreamType(streamName)
        if (am == null) {
            return mapOf(
                "volume" to 0.5,
                "isMuted" to false,
                "streamType" to streamName,
                "stepIndex" to 7,
                "maxSteps" to 15,
                "minSteps" to 0,
                "ringerMode" to "normal",
                "outputDeviceName" to "Android Speaker",
                "outputRoute" to "speaker",
                "outputDeviceId" to "default"
            )
        }

        val stepIndex = try {
            am.getStreamVolume(streamType)
        } catch (_: Throwable) {
            0
        }
        val minSteps = streamMapper.getMinStep(am, streamType)
        val maxSteps = streamMapper.getMaxStep(am, streamType)
        val normalized = readNormalizedVolume(streamType)
        val muted = readStreamMuted(streamType)
        val activeDevice = deviceManager.findActiveOutputDevice(
            readNormalizedVolume(AudioManager.STREAM_MUSIC),
            readStreamMuted(AudioManager.STREAM_MUSIC)
        )

        lastObservedVolumes[streamName] = normalized
        lastObservedMuted[streamName] = muted
        if (!muted && normalized > 0.001) {
            preMuteVolumes[streamName] = normalized
        }

        return mapOf(
            "volume" to normalized,
            "isMuted" to muted,
            "streamType" to streamName,
            "stepIndex" to stepIndex,
            "maxSteps" to maxSteps,
            "minSteps" to minSteps,
            "ringerMode" to readRingerModeWireName(),
            "outputDeviceName" to (activeDevice?.get("name") ?: "Built-in Speaker"),
            "outputRoute" to (activeDevice?.get("route") ?: "speaker"),
            "outputDeviceId" to (activeDevice?.get("id") ?: "default")
        )
    }

    fun setNormalizedVolume(
        streamName: String,
        targetVolume: Double,
        showUi: Boolean
    ): Map<String, Any?> {
        val am = audioManager ?: return buildVolumeStateMap(streamName)
        val streamType = streamMapper.mapStreamType(streamName)
        val oldVolume = readNormalizedVolume(streamType)
        val minStep = streamMapper.getMinStep(am, streamType)
        val maxStep = streamMapper.getMaxStep(am, streamType)
        val span = (maxStep - minStep).coerceAtLeast(1)
        val targetStep = (minStep + (targetVolume.coerceIn(0.0, 1.0) * span).roundToInt())
            .coerceIn(minStep, maxStep)

        val flags = if (showUi) AudioManager.FLAG_SHOW_UI else 0

        if (targetStep > 0 && readStreamMuted(streamType)) {
            try {
                am.adjustStreamVolume(streamType, AudioManager.ADJUST_UNMUTE, 0)
            } catch (_: Throwable) {
            }
        }

        am.setStreamVolume(streamType, targetStep, flags)
        val updatedState = buildVolumeStateMap(streamName)
        eventEmitter.emitVolumeChange(updatedState, oldVolume, "programmatic")
        return updatedState
    }

    fun stepStreamVolume(
        streamName: String,
        direction: String,
        showUi: Boolean
    ): Map<String, Any?> {
        val am = audioManager ?: return buildVolumeStateMap(streamName)
        val streamType = streamMapper.mapStreamType(streamName)
        val oldVolume = readNormalizedVolume(streamType)
        val flags = if (showUi) AudioManager.FLAG_SHOW_UI else 0

        val adjustDirection = when (direction) {
            "up" -> AudioManager.ADJUST_RAISE
            "down" -> AudioManager.ADJUST_LOWER
            "mute" -> AudioManager.ADJUST_TOGGLE_MUTE
            else -> AudioManager.ADJUST_SAME
        }
        am.adjustStreamVolume(streamType, adjustDirection, flags)
        val updatedState = buildVolumeStateMap(streamName)
        eventEmitter.emitVolumeChange(updatedState, oldVolume, "stepVolume")
        return updatedState
    }

    fun setStreamMuteState(
        streamName: String,
        muted: Boolean,
        showUi: Boolean
    ): Map<String, Any?> {
        val am = audioManager ?: return buildVolumeStateMap(streamName)
        val streamType = streamMapper.mapStreamType(streamName)
        val oldVolume = readNormalizedVolume(streamType)
        val flags = if (showUi) AudioManager.FLAG_SHOW_UI else 0

        if (muted && oldVolume > 0.001) {
            preMuteVolumes[streamName] = oldVolume
        }

        val direction = if (muted) AudioManager.ADJUST_MUTE else AudioManager.ADJUST_UNMUTE
        am.adjustStreamVolume(streamType, direction, flags)

        if (!muted && readNormalizedVolume(streamType) <= 0.001) {
            val restoreVol = preMuteVolumes[streamName] ?: 0.5
            return setNormalizedVolume(streamName, restoreVol, showUi)
        }

        val updatedState = buildVolumeStateMap(streamName)
        eventEmitter.emitVolumeChange(updatedState, oldVolume, "muteChange")
        return updatedState
    }

    fun checkDoNotDisturbAccess(): Boolean {
        val nm = notificationManager ?: return true
        return nm.isNotificationPolicyAccessGranted
    }

    fun openDoNotDisturbSettings(): Boolean {
        val ctx = activity ?: applicationContext ?: return false
        return try {
            val intent = Intent(Settings.ACTION_NOTIFICATION_POLICY_ACCESS_SETTINGS).apply {
                addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
            }
            ctx.startActivity(intent)
            true
        } catch (_: Throwable) {
            false
        }
    }

    fun applyRingerMode(modeName: String): String {
        val am = audioManager ?: return "unknown"
        val targetMode = when (modeName) {
            "normal" -> AudioManager.RINGER_MODE_NORMAL
            "vibrate" -> AudioManager.RINGER_MODE_VIBRATE
            "silent" -> AudioManager.RINGER_MODE_SILENT
            else -> AudioManager.RINGER_MODE_NORMAL
        }
        if ((targetMode == AudioManager.RINGER_MODE_SILENT ||
                am.ringerMode == AudioManager.RINGER_MODE_SILENT) &&
            !checkDoNotDisturbAccess()
        ) {
            throw SecurityException("Do Not Disturb access not granted.")
        }
        am.ringerMode = targetMode
        val state = buildVolumeStateMap(defaultStreamName)
        eventEmitter.emitVolumeChange(state, null, "ringerModeChange")
        return readRingerModeWireName()
    }
}
