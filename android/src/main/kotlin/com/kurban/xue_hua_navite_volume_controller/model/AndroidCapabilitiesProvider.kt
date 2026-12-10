package com.kurban.xue_hua_navite_volume_controller.model

import android.os.Build

internal class AndroidCapabilitiesProvider {

    fun buildCapabilitiesMap(): Map<String, Any?> {
        return mapOf(
            "platform" to "android",
            "supportsSystemVolumeControl" to true,
            "supportsMuteControl" to true,
            "supportsVolumeChangeListening" to true,
            "supportsHardwareButtonInterception" to true,
            "supportsSystemUIControl" to true,
            "supportsMultipleStreamTypes" to true,
            "supportsRingerMode" to true,
            "supportsAudioDeviceListing" to true,
            "supportsDeviceSelection" to (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S),
            "supportsAppVolumeControl" to false,
            "supportedStreams" to listOf(
                "media",
                "ring",
                "alarm",
                "notification",
                "voiceCall",
                "system",
                "accessibility",
                "dtmf"
            ),
            "audioBackend" to "Android AudioManager",
            "platformNotes" to listOf(
                "Supports 8 independent audio streams via AudioManager.STREAM_*.",
                "Switching into or out of Silent ringer mode requires Notification Policy (Do Not Disturb) access.",
                "Supports native system volume HUD control via AudioManager.FLAG_SHOW_UI and physical volume button interception."
            )
        )
    }
}
