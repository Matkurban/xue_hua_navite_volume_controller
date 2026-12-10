package com.kurban.xue_hua_navite_volume_controller.hardware

import android.view.KeyEvent
import android.view.Window

internal class VolumeKeyWindowCallback(
    private val delegate: Window.Callback,
    private val onHardwareButton: (direction: String, action: String, intercepted: Boolean) -> Unit
) : Window.Callback by delegate {

    @Volatile
    var isIntercepting: Boolean = true

    override fun dispatchKeyEvent(event: KeyEvent?): Boolean {
        if (isIntercepting && event != null) {
            val direction = when (event.keyCode) {
                KeyEvent.KEYCODE_VOLUME_UP -> "up"
                KeyEvent.KEYCODE_VOLUME_DOWN -> "down"
                KeyEvent.KEYCODE_VOLUME_MUTE -> "mute"
                else -> null
            }
            if (direction != null) {
                val actionName = when (event.action) {
                    KeyEvent.ACTION_DOWN -> "down"
                    KeyEvent.ACTION_UP -> "up"
                    else -> "press"
                }
                onHardwareButton(direction, actionName, true)
                return true
            }
        }
        return delegate.dispatchKeyEvent(event)
    }
}
