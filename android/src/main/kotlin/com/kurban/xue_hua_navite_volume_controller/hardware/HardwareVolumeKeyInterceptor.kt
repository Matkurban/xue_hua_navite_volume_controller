package com.kurban.xue_hua_navite_volume_controller.hardware

import android.app.Activity
import android.view.Window
import com.kurban.xue_hua_navite_volume_controller.observer.VolumeEventEmitter

internal class HardwareVolumeKeyInterceptor(
    private val eventEmitter: VolumeEventEmitter
) {

    private var activity: Activity? = null
    private var interceptEnabled: Boolean = false
    private var interceptedWindow: Window? = null
    private var originalWindowCallback: Window.Callback? = null
    private var installedCallback: VolumeKeyWindowCallback? = null

    fun setActivity(activity: Activity?) {
        if (activity == null) {
            restore()
            this.activity = null
            return
        }
        this.activity = activity
        if (interceptEnabled) {
            installIfNeeded()
        }
    }

    fun setInterceptEnabled(enabled: Boolean) {
        interceptEnabled = enabled
        if (enabled) {
            installIfNeeded()
        } else {
            restore()
        }
    }

    fun installIfNeeded() {
        val currentActivity = activity ?: return
        val window = currentActivity.window ?: return
        val existingInstalled = installedCallback
        if (interceptedWindow === window &&
            existingInstalled != null &&
            window.callback === existingInstalled
        ) {
            existingInstalled.isIntercepting = true
            return
        }

        restore()
        val currentCallback = window.callback ?: return
        val wrapper = VolumeKeyWindowCallback(currentCallback) { direction, action, intercepted ->
            eventEmitter.emitHardwareButton(direction, action, intercepted)
        }
        originalWindowCallback = currentCallback
        interceptedWindow = window
        installedCallback = wrapper
        window.callback = wrapper
    }

    fun restore() {
        val window = interceptedWindow
        val original = originalWindowCallback
        val installed = installedCallback

        installed?.isIntercepting = false

        if (window != null && original != null && installed != null && window.callback === installed) {
            try {
                window.callback = original
            } catch (_: Throwable) {
            }
        }

        interceptedWindow = null
        originalWindowCallback = null
        installedCallback = null
    }
}
