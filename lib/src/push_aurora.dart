// SPDX-FileCopyrightText: 2025 Open Mobile Platform LLC <community@omp.ru>
// SPDX-License-Identifier: BSD-3-Clause

import 'package:flutter/material.dart';
import 'package:flutter/services.dart';

class PushAurora {
  static const _methodChannel = MethodChannel('push_aurora_plugin_channel');

  static void registerWith() {}

  // Sets the application ID required for registering the app to receive push notifications
  // from Aurora Center. This method must be called after initializing the plugin.
  static Future<void> setApplicationId(String applicationId) async =>
      await _methodChannel.invokeMethod("set_application_id", {"applicationId": applicationId});

  // Method is necessary to determine the notification type: background or foreground.
  // The current state of the application is expected as the method argument.
  static Future<void> handleStateChange(AppLifecycleState state) async =>
      await _methodChannel.invokeMethod<String>("change_application_status", {"applicationStatus": state.name});

  // This method returns the code and description of the last error in
  // String format in case of an error or null in case there are no errors.
  static Future<String?> getRegistrationFailureError() async =>
      await _methodChannel.invokeMethod<String>("get_error_message");
}
