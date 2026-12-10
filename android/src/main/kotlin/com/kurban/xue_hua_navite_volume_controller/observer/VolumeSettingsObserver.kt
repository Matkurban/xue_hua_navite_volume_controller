package com.kurban.xue_hua_navite_volume_controller.observer

import android.database.ContentObserver
import android.os.Handler

internal class VolumeSettingsObserver(
    handler: Handler,
    private val onSettingsChanged: () -> Unit
) : ContentObserver(handler) {

    override fun onChange(selfChange: Boolean) {
        super.onChange(selfChange)
        onSettingsChanged()
    }
}
