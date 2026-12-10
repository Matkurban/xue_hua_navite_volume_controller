package com.kurban.xue_hua_navite_volume_controller.handler

import android.media.AudioManager
import com.kurban.xue_hua_navite_volume_controller.audio.AndroidAudioController
import com.kurban.xue_hua_navite_volume_controller.audio.AndroidStreamMapper
import com.kurban.xue_hua_navite_volume_controller.device.AndroidAudioDeviceManager
import com.kurban.xue_hua_navite_volume_controller.hardware.HardwareVolumeKeyInterceptor
import com.kurban.xue_hua_navite_volume_controller.model.AndroidCapabilitiesProvider
import com.kurban.xue_hua_navite_volume_controller.observer.VolumeObservationManager
import io.flutter.plugin.common.MethodCall
import io.flutter.plugin.common.MethodChannel.MethodCallHandler
import io.flutter.plugin.common.MethodChannel.Result

internal class VolumeMethodCallHandler(
    private val streamMapper: AndroidStreamMapper,
    private val audioController: AndroidAudioController,
    private val deviceManager: AndroidAudioDeviceManager,
    private val observationManager: VolumeObservationManager,
    private val keyInterceptor: HardwareVolumeKeyInterceptor,
    private val capabilitiesProvider: AndroidCapabilitiesProvider
) : MethodCallHandler {

    override fun onMethodCall(call: MethodCall, result: Result) {
        try {
            when (call.method) {
                "initialize" -> {
                    audioController.defaultStreamName =
                        call.argument<String>("defaultStream") ?: "media"
                    audioController.showSystemUI =
                        call.argument<Boolean>("showSystemUI") ?: false
                    val interceptButtons =
                        call.argument<Boolean>("interceptHardwareButtons") ?: false
                    val listenToVolumeChanges =
                        call.argument<Boolean>("listenToVolumeChanges") ?: true

                    if (listenToVolumeChanges) {
                        observationManager.start()
                    } else {
                        observationManager.stop()
                    }
                    keyInterceptor.setInterceptEnabled(interceptButtons)
                    result.success(
                        audioController.buildVolumeStateMap(audioController.defaultStreamName)
                    )
                }

                "getCapabilities" -> {
                    result.success(capabilitiesProvider.buildCapabilitiesMap())
                }

                "getVolumeState" -> {
                    val streamName =
                        call.argument<String>("streamType") ?: audioController.defaultStreamName
                    result.success(audioController.buildVolumeStateMap(streamName))
                }

                "getVolume" -> {
                    val streamName =
                        call.argument<String>("streamType") ?: audioController.defaultStreamName
                    result.success(
                        audioController.readNormalizedVolume(streamMapper.mapStreamType(streamName))
                    )
                }

                "setVolume" -> {
                    val streamName =
                        call.argument<String>("streamType") ?: audioController.defaultStreamName
                    val targetVolume = (call.argument<Number>("volume")?.toDouble() ?: 0.5)
                        .coerceIn(0.0, 1.0)
                    val showUi =
                        call.argument<Boolean>("showSystemUI") ?: audioController.showSystemUI
                    result.success(
                        audioController.setNormalizedVolume(streamName, targetVolume, showUi)
                    )
                }

                "adjustVolume" -> {
                    val streamName =
                        call.argument<String>("streamType") ?: audioController.defaultStreamName
                    val delta = (call.argument<Number>("delta")?.toDouble() ?: 0.0)
                        .coerceIn(-1.0, 1.0)
                    val showUi =
                        call.argument<Boolean>("showSystemUI") ?: audioController.showSystemUI
                    val current = audioController.readNormalizedVolume(
                        streamMapper.mapStreamType(streamName)
                    )
                    val target = (current + delta).coerceIn(0.0, 1.0)
                    result.success(
                        audioController.setNormalizedVolume(streamName, target, showUi)
                    )
                }

                "stepVolume" -> {
                    val streamName =
                        call.argument<String>("streamType") ?: audioController.defaultStreamName
                    val direction = call.argument<String>("direction") ?: "up"
                    val showUi =
                        call.argument<Boolean>("showSystemUI") ?: audioController.showSystemUI
                    result.success(
                        audioController.stepStreamVolume(streamName, direction, showUi)
                    )
                }

                "getAllStreamVolumes" -> {
                    result.success(audioController.readAllStreamVolumes())
                }

                "isMuted" -> {
                    val streamName =
                        call.argument<String>("streamType") ?: audioController.defaultStreamName
                    result.success(
                        audioController.readStreamMuted(streamMapper.mapStreamType(streamName))
                    )
                }

                "setMute" -> {
                    val streamName =
                        call.argument<String>("streamType") ?: audioController.defaultStreamName
                    val muted = call.argument<Boolean>("muted") ?: false
                    val showUi =
                        call.argument<Boolean>("showSystemUI") ?: audioController.showSystemUI
                    result.success(
                        audioController.setStreamMuteState(streamName, muted, showUi)
                    )
                }

                "toggleMute" -> {
                    val streamName =
                        call.argument<String>("streamType") ?: audioController.defaultStreamName
                    val showUi =
                        call.argument<Boolean>("showSystemUI") ?: audioController.showSystemUI
                    val currentlyMuted = audioController.readStreamMuted(
                        streamMapper.mapStreamType(streamName)
                    )
                    result.success(
                        audioController.setStreamMuteState(streamName, !currentlyMuted, showUi)
                    )
                }

                "getRingerMode" -> {
                    result.success(audioController.readRingerModeWireName())
                }

                "setRingerMode" -> {
                    val modeName = call.argument<String>("ringerMode") ?: "normal"
                    result.success(audioController.applyRingerMode(modeName))
                }

                "hasDoNotDisturbAccess" -> {
                    result.success(audioController.checkDoNotDisturbAccess())
                }

                "requestDoNotDisturbAccess" -> {
                    result.success(audioController.openDoNotDisturbSettings())
                }

                "setShowSystemUI" -> {
                    audioController.showSystemUI =
                        call.argument<Boolean>("showSystemUI") ?: false
                    result.success(null)
                }

                "setInterceptHardwareButtons" -> {
                    val intercept = call.argument<Boolean>("intercept") ?: false
                    keyInterceptor.setInterceptEnabled(intercept)
                    result.success(null)
                }

                "getOutputDevices" -> {
                    result.success(
                        deviceManager.listOutputDevices(
                            audioController.readNormalizedVolume(AudioManager.STREAM_MUSIC),
                            audioController.readStreamMuted(AudioManager.STREAM_MUSIC)
                        )
                    )
                }

                "getCurrentOutputDevice" -> {
                    result.success(
                        deviceManager.findActiveOutputDevice(
                            audioController.readNormalizedVolume(AudioManager.STREAM_MUSIC),
                            audioController.readStreamMuted(AudioManager.STREAM_MUSIC)
                        )
                    )
                }

                "setOutputDevice" -> {
                    val deviceId = call.argument<String>("deviceId") ?: ""
                    result.success(deviceManager.selectOutputDevice(deviceId))
                }

                "getAppVolume" -> {
                    result.success(audioController.readNormalizedVolume(AudioManager.STREAM_MUSIC))
                }

                "setAppVolume" -> {
                    val target = (call.argument<Number>("volume")?.toDouble() ?: 1.0)
                        .coerceIn(0.0, 1.0)
                    audioController.setNormalizedVolume("media", target, false)
                    result.success(audioController.readNormalizedVolume(AudioManager.STREAM_MUSIC))
                }

                "dispose" -> {
                    observationManager.stop()
                    keyInterceptor.restore()
                    result.success(null)
                }

                else -> result.notImplemented()
            }
        } catch (se: SecurityException) {
            result.error(
                "DND_PERMISSION_REQUIRED",
                "Modifying Do Not Disturb / Silent mode requires Notification Policy access: ${se.message}",
                null
            )
        } catch (t: Throwable) {
            result.error(
                "ANDROID_VOLUME_ERROR",
                t.message ?: "Unexpected Android audio volume error.",
                null
            )
        }
    }
}
