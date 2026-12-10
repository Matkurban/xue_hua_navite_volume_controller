package com.kurban.xue_hua_navite_volume_controller.observer

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.media.AudioManager

internal const val ACTION_VOLUME_CHANGED = "android.media.VOLUME_CHANGED_ACTION"
internal const val EXTRA_VOLUME_STREAM_TYPE = "android.media.EXTRA_VOLUME_STREAM_TYPE"

internal class VolumeBroadcastReceiver(
    private val onVolumeBroadcast: (streamInt: Int) -> Unit,
    private val onRingerModeBroadcast: () -> Unit
) : BroadcastReceiver() {

    override fun onReceive(context: Context?, intent: Intent?) {
        val action = intent?.action ?: return
        if (action == ACTION_VOLUME_CHANGED) {
            val streamInt = intent.getIntExtra(
                EXTRA_VOLUME_STREAM_TYPE,
                AudioManager.STREAM_MUSIC
            )
            onVolumeBroadcast(streamInt)
        } else if (action == AudioManager.RINGER_MODE_CHANGED_ACTION) {
            onRingerModeBroadcast()
        }
    }
}
