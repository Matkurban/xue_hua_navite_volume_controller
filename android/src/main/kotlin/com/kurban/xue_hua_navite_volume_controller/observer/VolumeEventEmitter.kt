package com.kurban.xue_hua_navite_volume_controller.observer

import android.os.Handler
import android.os.Looper
import io.flutter.plugin.common.MethodChannel

internal class VolumeEventEmitter {

    private var mainHandler: Handler? = null
    private var channel: MethodChannel? = null

    @Volatile
    private var isAttached: Boolean = false

    fun attach(channel: MethodChannel) {
        this.channel = channel
        if (mainHandler == null) {
            mainHandler = Handler(Looper.getMainLooper())
        }
        isAttached = true
    }

    fun detach() {
        isAttached = false
        mainHandler?.removeCallbacksAndMessages(null)
        channel = null
    }

    fun getMainHandler(): Handler {
        val existing = mainHandler
        if (existing != null) {
            return existing
        }
        val created = Handler(Looper.getMainLooper())
        mainHandler = created
        return created
    }

    fun emitVolumeChange(
        stateMap: Map<String, Any?>,
        oldVolume: Double?,
        reason: String
    ) {
        if (!isAttached) return
        val handler = mainHandler ?: return
        handler.post {
            if (!isAttached) return@post
            val activeChannel = channel ?: return@post
            try {
                activeChannel.invokeMethod(
                    "onVolumeChanged",
                    mapOf(
                        "state" to stateMap,
                        "oldVolume" to oldVolume,
                        "reason" to reason,
                        "timestamp" to System.currentTimeMillis()
                    )
                )
            } catch (_: Throwable) {
            }
        }
    }

    fun emitHardwareButton(
        direction: String,
        action: String,
        intercepted: Boolean
    ) {
        if (!isAttached) return
        val handler = mainHandler ?: return
        handler.post {
            if (!isAttached) return@post
            val activeChannel = channel ?: return@post
            try {
                activeChannel.invokeMethod(
                    "onHardwareButton",
                    mapOf(
                        "direction" to direction,
                        "action" to action,
                        "intercepted" to intercepted,
                        "timestamp" to System.currentTimeMillis()
                    )
                )
            } catch (_: Throwable) {
            }
        }
    }
}
