package com.kurban.xue_hua_navite_volume_controller.device

import android.media.AudioDeviceInfo
import android.media.AudioManager
import android.os.Build

internal class AndroidAudioDeviceManager {

    private var audioManager: AudioManager? = null

    fun attach(audioManager: AudioManager?) {
        this.audioManager = audioManager
    }

    fun detach() {
        this.audioManager = null
    }

    fun listOutputDevices(
        currentVolume: Double,
        currentMuted: Boolean
    ): List<Map<String, Any?>> {
        val am = audioManager ?: return emptyList()
        val devices = am.getDevices(AudioManager.GET_DEVICES_OUTPUTS)

        var highestPriorityId: Int? = null
        var highestPriority = -1
        for (dev in devices) {
            val route = classifyDeviceRoute(dev.type)
            val priority = routePriority(route)
            if (priority > highestPriority) {
                highestPriority = priority
                highestPriorityId = dev.id
            }
        }

        val result = mutableListOf<Map<String, Any?>>()
        val seenRoutes = mutableSetOf<String>()
        for (dev in devices) {
            val route = classifyDeviceRoute(dev.type)
            val name = friendlyDeviceName(dev, route)
            val key = "${dev.id}_$route"
            if (seenRoutes.add(key)) {
                result.add(
                    mapOf(
                        "id" to dev.id.toString(),
                        "name" to name,
                        "route" to route,
                        "isDefault" to (dev.id == highestPriorityId),
                        "isOutput" to dev.isSink,
                        "isInput" to dev.isSource,
                        "volume" to currentVolume,
                        "isMuted" to currentMuted
                    )
                )
            }
        }
        return result
    }

    fun findActiveOutputDevice(
        currentVolume: Double,
        currentMuted: Boolean
    ): Map<String, Any?>? {
        val devices = listOutputDevices(currentVolume, currentMuted)
        return devices.firstOrNull { it["isDefault"] == true } ?: devices.firstOrNull()
    }

    fun selectOutputDevice(deviceId: String): Boolean {
        val am = audioManager ?: return false
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            val targetId = deviceId.toIntOrNull() ?: return false
            val target = am.availableCommunicationDevices.firstOrNull { it.id == targetId }
                ?: am.getDevices(AudioManager.GET_DEVICES_OUTPUTS).firstOrNull { it.id == targetId }
            if (target != null) {
                return try {
                    am.setCommunicationDevice(target)
                } catch (_: Throwable) {
                    false
                }
            }
        }
        return false
    }

    private fun classifyDeviceRoute(type: Int): String {
        return when (type) {
            AudioDeviceInfo.TYPE_BUILTIN_SPEAKER,
            AudioDeviceInfo.TYPE_BUILTIN_SPEAKER_SAFE -> "speaker"
            AudioDeviceInfo.TYPE_BUILTIN_EARPIECE -> "earpiece"
            AudioDeviceInfo.TYPE_WIRED_HEADSET,
            AudioDeviceInfo.TYPE_WIRED_HEADPHONES,
            AudioDeviceInfo.TYPE_LINE_ANALOG,
            AudioDeviceInfo.TYPE_AUX_LINE -> "wiredHeadset"
            AudioDeviceInfo.TYPE_BLUETOOTH_A2DP,
            AudioDeviceInfo.TYPE_BLUETOOTH_SCO -> "bluetooth"
            AudioDeviceInfo.TYPE_USB_DEVICE,
            AudioDeviceInfo.TYPE_USB_ACCESSORY,
            AudioDeviceInfo.TYPE_USB_HEADSET -> "usb"
            AudioDeviceInfo.TYPE_HDMI,
            AudioDeviceInfo.TYPE_HDMI_ARC,
            AudioDeviceInfo.TYPE_HDMI_EARC -> "hdmi"
            else -> {
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S &&
                    (type == AudioDeviceInfo.TYPE_BLE_HEADSET ||
                        type == AudioDeviceInfo.TYPE_BLE_SPEAKER ||
                        type == AudioDeviceInfo.TYPE_BLE_BROADCAST)
                ) {
                    "bluetooth"
                } else {
                    "speaker"
                }
            }
        }
    }

    private fun friendlyDeviceName(device: AudioDeviceInfo, route: String): String {
        val productName = device.productName?.toString()?.trim().orEmpty()
        if (productName.isNotEmpty() && !productName.equals(Build.MODEL, ignoreCase = true)) {
            return productName
        }
        return when (route) {
            "bluetooth" -> "Bluetooth Audio (${productName.ifEmpty { "Device" }})"
            "wiredHeadset" -> "Wired Headphones"
            "usb" -> "USB Audio Device"
            "hdmi" -> "HDMI Audio Output"
            "earpiece" -> "Built-in Earpiece"
            else -> "Built-in Speaker"
        }
    }

    private fun routePriority(route: String): Int {
        return when (route) {
            "usb" -> 50
            "wiredHeadset" -> 45
            "bluetooth" -> 40
            "hdmi" -> 35
            "speaker" -> 20
            "earpiece" -> 10
            else -> 0
        }
    }
}
