package com.kurban.xue_hua_navite_volume_controller.audio

import android.media.AudioManager
import android.os.Build

internal class AndroidStreamMapper {

    val allStreamNames: List<String> = listOf(
        "media",
        "ring",
        "alarm",
        "notification",
        "voiceCall",
        "system",
        "accessibility",
        "dtmf"
    )

    fun mapStreamType(streamName: String): Int {
        return when (streamName) {
            "media" -> AudioManager.STREAM_MUSIC
            "ring" -> AudioManager.STREAM_RING
            "alarm" -> AudioManager.STREAM_ALARM
            "notification" -> AudioManager.STREAM_NOTIFICATION
            "voiceCall" -> AudioManager.STREAM_VOICE_CALL
            "system" -> AudioManager.STREAM_SYSTEM
            "accessibility" -> if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                AudioManager.STREAM_ACCESSIBILITY
            } else {
                AudioManager.STREAM_MUSIC
            }
            "dtmf" -> AudioManager.STREAM_DTMF
            else -> AudioManager.STREAM_MUSIC
        }
    }

    fun reverseMapStreamType(streamInt: Int): String {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O &&
            streamInt == AudioManager.STREAM_ACCESSIBILITY
        ) {
            return "accessibility"
        }
        return when (streamInt) {
            AudioManager.STREAM_MUSIC -> "media"
            AudioManager.STREAM_RING -> "ring"
            AudioManager.STREAM_ALARM -> "alarm"
            AudioManager.STREAM_NOTIFICATION -> "notification"
            AudioManager.STREAM_VOICE_CALL -> "voiceCall"
            AudioManager.STREAM_SYSTEM -> "system"
            AudioManager.STREAM_DTMF -> "dtmf"
            else -> "media"
        }
    }

    fun getMinStep(audioManager: AudioManager, streamType: Int): Int {
        return if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            try {
                audioManager.getStreamMinVolume(streamType)
            } catch (_: Throwable) {
                0
            }
        } else {
            0
        }
    }

    fun getMaxStep(audioManager: AudioManager, streamType: Int): Int {
        return try {
            audioManager.getStreamMaxVolume(streamType).coerceAtLeast(1)
        } catch (_: Throwable) {
            15
        }
    }
}
