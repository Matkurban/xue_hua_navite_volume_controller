#include "include/xue_hua_navite_volume_controller/xue_hua_navite_volume_controller_plugin.h"

#include <flutter_linux/flutter_linux.h>
#include <gtk/gtk.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

#include "audio/linux_volume_controller.h"
#include "device/linux_audio_device_manager.h"
#include "model/linux_capabilities_provider.h"
#include "xue_hua_navite_volume_controller_plugin_private.h"

using xue_hua_navite_volume_controller::LinuxAudioDeviceManager;
using xue_hua_navite_volume_controller::LinuxCapabilitiesProvider;
using xue_hua_navite_volume_controller::LinuxVolumeController;

#define XUE_HUA_NAVITE_VOLUME_CONTROLLER_PLUGIN(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST(                       \
      (obj), xue_hua_navite_volume_controller_plugin_get_type(), \
      XueHuaNaviteVolumeControllerPlugin))

struct _XueHuaNaviteVolumeControllerPlugin {
  GObject parent_instance;
  FlMethodChannel* channel;
  gchar* default_stream;
  gdouble pre_mute_volume;
  gdouble last_volume;
  gboolean last_muted;
  guint poll_timer_id;
};

G_DEFINE_TYPE(XueHuaNaviteVolumeControllerPlugin,
              xue_hua_navite_volume_controller_plugin,
              g_object_get_type())

namespace {

FlValue* BuildVolumeStateFlValue(XueHuaNaviteVolumeControllerPlugin* self,
                                 const gchar* stream_name) {
  double vol = 0.5;
  bool muted = false;
  LinuxVolumeController::QueryVolumeAndMute(&vol, &muted);

  self->last_volume = vol;
  self->last_muted = muted;
  if (!muted && vol > 0.0001) {
    self->pre_mute_volume = vol;
  }

  g_autoptr(FlValue) current_dev =
      LinuxAudioDeviceManager::GetCurrentOutputDevice(vol, muted);
  const char* dev_name = "Linux Default Audio Sink";
  const char* dev_route = "speaker";
  const char* dev_id = "Linux Default Audio Sink";
  if (current_dev && fl_value_get_type(current_dev) == FL_VALUE_TYPE_MAP) {
    FlValue* name_val = fl_value_lookup_string(current_dev, "name");
    if (name_val && fl_value_get_type(name_val) == FL_VALUE_TYPE_STRING) {
      dev_name = fl_value_get_string(name_val);
    }
    FlValue* route_val = fl_value_lookup_string(current_dev, "route");
    if (route_val && fl_value_get_type(route_val) == FL_VALUE_TYPE_STRING) {
      dev_route = fl_value_get_string(route_val);
    }
    FlValue* id_val = fl_value_lookup_string(current_dev, "id");
    if (id_val && fl_value_get_type(id_val) == FL_VALUE_TYPE_STRING) {
      dev_id = fl_value_get_string(id_val);
    }
  }

  FlValue* map = fl_value_new_map();
  fl_value_set_string_take(map, "volume", fl_value_new_float(vol));
  fl_value_set_string_take(map, "isMuted", fl_value_new_bool(muted));
  fl_value_set_string_take(
      map, "streamType",
      fl_value_new_string(stream_name ? stream_name : "media"));
  fl_value_set_string_take(
      map, "stepIndex",
      fl_value_new_int(static_cast<int64_t>(std::round(vol * 100.0))));
  fl_value_set_string_take(map, "maxSteps", fl_value_new_int(100));
  fl_value_set_string_take(map, "minSteps", fl_value_new_int(0));
  fl_value_set_string_take(map, "ringerMode",
                           fl_value_new_string(muted ? "silent" : "normal"));
  fl_value_set_string_take(map, "outputDeviceName",
                           fl_value_new_string(dev_name));
  fl_value_set_string_take(map, "outputRoute", fl_value_new_string(dev_route));
  fl_value_set_string_take(map, "outputDeviceId", fl_value_new_string(dev_id));
  return map;
}

void EmitLinuxVolumeChange(XueHuaNaviteVolumeControllerPlugin* self,
                           FlValue* state_value,
                           double old_volume,
                           const char* reason) {
  if (!self->channel) return;
  g_autoptr(FlValue) event = fl_value_new_map();
  fl_value_set_string(event, "state", state_value);
  fl_value_set_string_take(event, "oldVolume", fl_value_new_float(old_volume));
  fl_value_set_string_take(event, "reason", fl_value_new_string(reason));
  gint64 now_ms = g_get_real_time() / 1000;
  fl_value_set_string_take(event, "timestamp", fl_value_new_int(now_ms));

  fl_method_channel_invoke_method(self->channel, "onVolumeChanged", event,
                                  nullptr, nullptr, nullptr);
}

gboolean OnLinuxVolumePollTick(gpointer user_data) {
  XueHuaNaviteVolumeControllerPlugin* self =
      XUE_HUA_NAVITE_VOLUME_CONTROLLER_PLUGIN(user_data);
  double current_vol = 0.5;
  bool current_muted = false;
  LinuxVolumeController::QueryVolumeAndMute(&current_vol, &current_muted);

  if (std::abs(current_vol - self->last_volume) > 0.005 ||
      current_muted != static_cast<bool>(self->last_muted)) {
    double prev_vol = self->last_volume;
    g_autoptr(FlValue) state =
        BuildVolumeStateFlValue(self, self->default_stream);
    EmitLinuxVolumeChange(self, state, prev_vol, "system");
  }
  return G_SOURCE_CONTINUE;
}

}  // namespace

FlMethodResponse* get_linux_capabilities() {
  return LinuxCapabilitiesProvider::BuildCapabilitiesResponse();
}

static void xue_hua_navite_volume_controller_plugin_handle_method_call(
    XueHuaNaviteVolumeControllerPlugin* self,
    FlMethodCall* method_call) {
  g_autoptr(FlMethodResponse) response = nullptr;
  const gchar* method = fl_method_call_get_name(method_call);
  FlValue* args = fl_method_call_get_args(method_call);

  auto get_str_arg = [&](const char* key, const char* fallback) -> const char* {
    if (args && fl_value_get_type(args) == FL_VALUE_TYPE_MAP) {
      FlValue* v = fl_value_lookup_string(args, key);
      if (v && fl_value_get_type(v) == FL_VALUE_TYPE_STRING) {
        return fl_value_get_string(v);
      }
    }
    return fallback;
  };

  auto get_double_arg = [&](const char* key, double fallback) -> double {
    if (args && fl_value_get_type(args) == FL_VALUE_TYPE_MAP) {
      FlValue* v = fl_value_lookup_string(args, key);
      if (v) {
        if (fl_value_get_type(v) == FL_VALUE_TYPE_FLOAT) {
          return fl_value_get_float(v);
        }
        if (fl_value_get_type(v) == FL_VALUE_TYPE_INT) {
          return static_cast<double>(fl_value_get_int(v));
        }
      }
    }
    return fallback;
  };

  auto get_bool_arg = [&](const char* key, bool fallback) -> bool {
    if (args && fl_value_get_type(args) == FL_VALUE_TYPE_MAP) {
      FlValue* v = fl_value_lookup_string(args, key);
      if (v && fl_value_get_type(v) == FL_VALUE_TYPE_BOOL) {
        return fl_value_get_bool(v);
      }
    }
    return fallback;
  };

  if (strcmp(method, "initialize") == 0) {
    const char* stream = get_str_arg("defaultStream", "media");
    g_free(self->default_stream);
    self->default_stream = g_strdup(stream);
    bool listen = get_bool_arg("listenToVolumeChanges", true);
    if (listen) {
      if (self->poll_timer_id == 0) {
        self->poll_timer_id = g_timeout_add(350, OnLinuxVolumePollTick, self);
      }
    } else if (self->poll_timer_id != 0) {
      g_source_remove(self->poll_timer_id);
      self->poll_timer_id = 0;
    }
    g_autoptr(FlValue) state =
        BuildVolumeStateFlValue(self, self->default_stream);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(state));
  } else if (strcmp(method, "getCapabilities") == 0) {
    response = LinuxCapabilitiesProvider::BuildCapabilitiesResponse();
  } else if (strcmp(method, "getVolumeState") == 0) {
    const char* stream = get_str_arg("streamType", self->default_stream);
    g_autoptr(FlValue) state = BuildVolumeStateFlValue(self, stream);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(state));
  } else if (strcmp(method, "getVolume") == 0) {
    double vol = 0.5;
    bool muted = false;
    LinuxVolumeController::QueryVolumeAndMute(&vol, &muted);
    g_autoptr(FlValue) res = fl_value_new_float(vol);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(res));
  } else if (strcmp(method, "setVolume") == 0) {
    const char* stream = get_str_arg("streamType", self->default_stream);
    double target = std::clamp(get_double_arg("volume", 0.5), 0.0, 1.0);
    double old_vol = self->last_volume;
    LinuxVolumeController::ApplyVolume(target);
    g_autoptr(FlValue) state = BuildVolumeStateFlValue(self, stream);
    EmitLinuxVolumeChange(self, state, old_vol, "programmatic");
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(state));
  } else if (strcmp(method, "adjustVolume") == 0) {
    const char* stream = get_str_arg("streamType", self->default_stream);
    double delta = std::clamp(get_double_arg("delta", 0.0), -1.0, 1.0);
    double vol = 0.5;
    bool muted = false;
    LinuxVolumeController::QueryVolumeAndMute(&vol, &muted);
    double target = std::clamp(vol + delta, 0.0, 1.0);
    LinuxVolumeController::ApplyVolume(target);
    g_autoptr(FlValue) state = BuildVolumeStateFlValue(self, stream);
    EmitLinuxVolumeChange(self, state, vol, "adjustVolume");
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(state));
  } else if (strcmp(method, "stepVolume") == 0) {
    const char* stream = get_str_arg("streamType", self->default_stream);
    const char* direction = get_str_arg("direction", "up");
    double vol = 0.5;
    bool muted = false;
    LinuxVolumeController::QueryVolumeAndMute(&vol, &muted);
    if (strcmp(direction, "mute") == 0) {
      LinuxVolumeController::ApplyMute(!muted);
    } else {
      double step = (strcmp(direction, "up") == 0) ? 0.05 : -0.05;
      LinuxVolumeController::ApplyVolume(std::clamp(vol + step, 0.0, 1.0));
    }
    g_autoptr(FlValue) state = BuildVolumeStateFlValue(self, stream);
    EmitLinuxVolumeChange(self, state, vol, "stepVolume");
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(state));
  } else if (strcmp(method, "getAllStreamVolumes") == 0) {
    double vol = 0.5;
    bool muted = false;
    LinuxVolumeController::QueryVolumeAndMute(&vol, &muted);
    g_autoptr(FlValue) map = fl_value_new_map();
    fl_value_set_string_take(map, "media", fl_value_new_float(vol));
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(map));
  } else if (strcmp(method, "isMuted") == 0) {
    double vol = 0.5;
    bool muted = false;
    LinuxVolumeController::QueryVolumeAndMute(&vol, &muted);
    g_autoptr(FlValue) res = fl_value_new_bool(muted);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(res));
  } else if (strcmp(method, "setMute") == 0) {
    const char* stream = get_str_arg("streamType", self->default_stream);
    bool muted = get_bool_arg("muted", false);
    double old_vol = self->last_volume;
    LinuxVolumeController::ApplyMute(muted);
    if (!muted && old_vol <= 0.0001) {
      LinuxVolumeController::ApplyVolume(
          self->pre_mute_volume > 0.0001 ? self->pre_mute_volume : 0.5);
    }
    g_autoptr(FlValue) state = BuildVolumeStateFlValue(self, stream);
    EmitLinuxVolumeChange(self, state, old_vol, "muteChange");
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(state));
  } else if (strcmp(method, "toggleMute") == 0) {
    const char* stream = get_str_arg("streamType", self->default_stream);
    double vol = 0.5;
    bool muted = false;
    LinuxVolumeController::QueryVolumeAndMute(&vol, &muted);
    LinuxVolumeController::ApplyMute(!muted);
    g_autoptr(FlValue) state = BuildVolumeStateFlValue(self, stream);
    EmitLinuxVolumeChange(self, state, vol, "muteChange");
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(state));
  } else if (strcmp(method, "getRingerMode") == 0) {
    double vol = 0.5;
    bool muted = false;
    LinuxVolumeController::QueryVolumeAndMute(&vol, &muted);
    g_autoptr(FlValue) res = fl_value_new_string(muted ? "silent" : "normal");
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(res));
  } else if (strcmp(method, "setRingerMode") == 0) {
    const char* mode = get_str_arg("ringerMode", "normal");
    bool should_mute =
        (strcmp(mode, "silent") == 0 || strcmp(mode, "vibrate") == 0);
    LinuxVolumeController::ApplyMute(should_mute);
    g_autoptr(FlValue) res =
        fl_value_new_string(should_mute ? "silent" : "normal");
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(res));
  } else if (strcmp(method, "hasDoNotDisturbAccess") == 0 ||
             strcmp(method, "requestDoNotDisturbAccess") == 0) {
    g_autoptr(FlValue) res = fl_value_new_bool(TRUE);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(res));
  } else if (strcmp(method, "setShowSystemUI") == 0 ||
             strcmp(method, "setInterceptHardwareButtons") == 0) {
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (strcmp(method, "getOutputDevices") == 0) {
    double vol = 0.5;
    bool muted = false;
    LinuxVolumeController::QueryVolumeAndMute(&vol, &muted);
    g_autoptr(FlValue) list =
        LinuxAudioDeviceManager::ListOutputDevices(vol, muted);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(list));
  } else if (strcmp(method, "getCurrentOutputDevice") == 0) {
    double vol = 0.5;
    bool muted = false;
    LinuxVolumeController::QueryVolumeAndMute(&vol, &muted);
    g_autoptr(FlValue) dev =
        LinuxAudioDeviceManager::GetCurrentOutputDevice(vol, muted);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(dev));
  } else if (strcmp(method, "setOutputDevice") == 0) {
    const char* device_id = get_str_arg("deviceId", "");
    bool ok = LinuxAudioDeviceManager::SetOutputDevice(
        device_id ? std::string(device_id) : std::string());
    if (ok) {
      double prev_vol = self->last_volume;
      g_autoptr(FlValue) state =
          BuildVolumeStateFlValue(self, self->default_stream);
      EmitLinuxVolumeChange(self, state, prev_vol, "routeChange");
    }
    g_autoptr(FlValue) res = fl_value_new_bool(ok);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(res));
  } else if (strcmp(method, "getAppVolume") == 0) {
    double vol = 0.5;
    bool muted = false;
    LinuxVolumeController::QueryVolumeAndMute(&vol, &muted);
    g_autoptr(FlValue) res = fl_value_new_float(vol);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(res));
  } else if (strcmp(method, "setAppVolume") == 0) {
    double target = std::clamp(get_double_arg("volume", 1.0), 0.0, 1.0);
    LinuxVolumeController::ApplyVolume(target);
    g_autoptr(FlValue) res = fl_value_new_float(target);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(res));
  } else if (strcmp(method, "dispose") == 0) {
    if (self->poll_timer_id != 0) {
      g_source_remove(self->poll_timer_id);
      self->poll_timer_id = 0;
    }
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else {
    response = FL_METHOD_RESPONSE(fl_method_not_implemented_response_new());
  }

  fl_method_call_respond(method_call, response, nullptr);
}

static void xue_hua_navite_volume_controller_plugin_dispose(GObject* object) {
  XueHuaNaviteVolumeControllerPlugin* self =
      XUE_HUA_NAVITE_VOLUME_CONTROLLER_PLUGIN(object);
  if (self->poll_timer_id != 0) {
    g_source_remove(self->poll_timer_id);
    self->poll_timer_id = 0;
  }
  g_clear_object(&self->channel);
  g_free(self->default_stream);
  self->default_stream = nullptr;
  G_OBJECT_CLASS(xue_hua_navite_volume_controller_plugin_parent_class)
      ->dispose(object);
}

static void xue_hua_navite_volume_controller_plugin_class_init(
    XueHuaNaviteVolumeControllerPluginClass* klass) {
  G_OBJECT_CLASS(klass)->dispose =
      xue_hua_navite_volume_controller_plugin_dispose;
}

static void xue_hua_navite_volume_controller_plugin_init(
    XueHuaNaviteVolumeControllerPlugin* self) {
  self->channel = nullptr;
  self->default_stream = g_strdup("media");
  self->pre_mute_volume = 0.5;
  self->last_volume = 0.5;
  self->last_muted = FALSE;
  self->poll_timer_id = 0;
}

static void method_call_cb(FlMethodChannel* /*channel*/,
                           FlMethodCall* method_call,
                           gpointer user_data) {
  XueHuaNaviteVolumeControllerPlugin* plugin =
      XUE_HUA_NAVITE_VOLUME_CONTROLLER_PLUGIN(user_data);
  xue_hua_navite_volume_controller_plugin_handle_method_call(plugin,
                                                             method_call);
}

void xue_hua_navite_volume_controller_plugin_register_with_registrar(
    FlPluginRegistrar* registrar) {
  XueHuaNaviteVolumeControllerPlugin* plugin =
      XUE_HUA_NAVITE_VOLUME_CONTROLLER_PLUGIN(g_object_new(
          xue_hua_navite_volume_controller_plugin_get_type(), nullptr));

  g_autoptr(FlStandardMethodCodec) codec = fl_standard_method_codec_new();
  FlMethodChannel* channel =
      fl_method_channel_new(fl_plugin_registrar_get_messenger(registrar),
                            "xue_hua_navite_volume_controller",
                            FL_METHOD_CODEC(codec));
  plugin->channel = FL_METHOD_CHANNEL(g_object_ref(channel));
  fl_method_channel_set_method_call_handler(channel, method_call_cb,
                                            g_object_ref(plugin),
                                            g_object_unref);

  g_object_unref(channel);
  g_object_unref(plugin);
}
