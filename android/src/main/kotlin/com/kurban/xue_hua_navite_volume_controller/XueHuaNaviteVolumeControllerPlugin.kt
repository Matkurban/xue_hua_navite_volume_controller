package com.kurban.xue_hua_navite_volume_controller

import android.app.NotificationManager
import android.content.Context
import android.media.AudioManager
import com.kurban.xue_hua_navite_volume_controller.audio.AndroidAudioController
import com.kurban.xue_hua_navite_volume_controller.audio.AndroidStreamMapper
import com.kurban.xue_hua_navite_volume_controller.device.AndroidAudioDeviceManager
import com.kurban.xue_hua_navite_volume_controller.handler.VolumeMethodCallHandler
import com.kurban.xue_hua_navite_volume_controller.hardware.HardwareVolumeKeyInterceptor
import com.kurban.xue_hua_navite_volume_controller.model.AndroidCapabilitiesProvider
import com.kurban.xue_hua_navite_volume_controller.observer.VolumeEventEmitter
import com.kurban.xue_hua_navite_volume_controller.observer.VolumeObservationManager
import io.flutter.embedding.engine.plugins.FlutterPlugin
import io.flutter.embedding.engine.plugins.activity.ActivityAware
import io.flutter.embedding.engine.plugins.activity.ActivityPluginBinding
import io.flutter.plugin.common.MethodCall
import io.flutter.plugin.common.MethodChannel
import io.flutter.plugin.common.MethodChannel.MethodCallHandler
import io.flutter.plugin.common.MethodChannel.Result

/**
 * Native Android implementation of `xue_hua_navite_volume_controller`.
 */
class XueHuaNaviteVolumeControllerPlugin :
    FlutterPlugin,
    MethodCallHandler,
    ActivityAware {

    private var channel: MethodChannel? = null

    private val streamMapper = AndroidStreamMapper()
    private val deviceManager = AndroidAudioDeviceManager()
    private val eventEmitter = VolumeEventEmitter()
    private val audioController = AndroidAudioController(
        streamMapper = streamMapper,
        deviceManager = deviceManager,
        eventEmitter = eventEmitter
    )
    private val observationManager = VolumeObservationManager(
        streamMapper = streamMapper,
        audioController = audioController,
        eventEmitter = eventEmitter
    )
    private val keyInterceptor = HardwareVolumeKeyInterceptor(eventEmitter = eventEmitter)
    private val capabilitiesProvider = AndroidCapabilitiesProvider()
    private val methodCallHandler = VolumeMethodCallHandler(
        streamMapper = streamMapper,
        audioController = audioController,
        deviceManager = deviceManager,
        observationManager = observationManager,
        keyInterceptor = keyInterceptor,
        capabilitiesProvider = capabilitiesProvider
    )

    override fun onAttachedToEngine(flutterPluginBinding: FlutterPlugin.FlutterPluginBinding) {
        val context = flutterPluginBinding.applicationContext
        val audioManager = context.getSystemService(Context.AUDIO_SERVICE) as? AudioManager
        val notificationManager =
            context.getSystemService(Context.NOTIFICATION_SERVICE) as? NotificationManager

        deviceManager.attach(audioManager)
        audioController.attach(context, audioManager, notificationManager)
        observationManager.attach(context, audioManager)

        val methodChannel = MethodChannel(
            flutterPluginBinding.binaryMessenger,
            "xue_hua_navite_volume_controller"
        )
        channel = methodChannel
        eventEmitter.attach(methodChannel)
        methodChannel.setMethodCallHandler(this)
    }

    override fun onDetachedFromEngine(binding: FlutterPlugin.FlutterPluginBinding) {
        observationManager.detach()
        keyInterceptor.restore()
        eventEmitter.detach()
        channel?.setMethodCallHandler(null)
        channel = null
        audioController.detach()
        deviceManager.detach()
    }

    override fun onAttachedToActivity(binding: ActivityPluginBinding) {
        audioController.setActivity(binding.activity)
        keyInterceptor.setActivity(binding.activity)
    }

    override fun onDetachedFromActivityForConfigChanges() {
        keyInterceptor.setActivity(null)
        audioController.setActivity(null)
    }

    override fun onReattachedToActivityForConfigChanges(binding: ActivityPluginBinding) {
        audioController.setActivity(binding.activity)
        keyInterceptor.setActivity(binding.activity)
    }

    override fun onDetachedFromActivity() {
        keyInterceptor.setActivity(null)
        audioController.setActivity(null)
    }

    override fun onMethodCall(call: MethodCall, result: Result) {
        methodCallHandler.onMethodCall(call, result)
    }
}
