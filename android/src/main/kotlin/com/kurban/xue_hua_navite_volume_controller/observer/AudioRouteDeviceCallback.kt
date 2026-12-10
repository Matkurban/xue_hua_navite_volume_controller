package com.kurban.xue_hua_navite_volume_controller.observer

import android.media.AudioDeviceCallback
import android.media.AudioDeviceInfo

internal class AudioRouteDeviceCallback(
    private val onRouteChanged: () -> Unit
) : AudioDeviceCallback() {

    override fun onAudioDevicesAdded(addedDevices: Array<out AudioDeviceInfo>?) {
        onRouteChanged()
    }

    override fun onAudioDevicesRemoved(removedDevices: Array<out AudioDeviceInfo>?) {
        onRouteChanged()
    }
}
