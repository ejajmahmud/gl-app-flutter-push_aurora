// SPDX-FileCopyrightText: 2025 Open Mobile Platform LLC <community@omp.ru>
// SPDX-License-Identifier: BSD-3-Clause

import 'dart:async';
import 'package:push/push.dart';
import 'package:flutter/material.dart' hide Notification;
import 'package:push_aurora/push_aurora.dart';

void main() {
  runApp(const MyApp());
}

class MyApp extends StatefulWidget {
  const MyApp({super.key});

  @override
  State<MyApp> createState() => _MyAppState();
}

class _MyAppState extends State<MyApp> {
  final List<PushInfo> _pushesList = [];
  late Push pushAuroraPlugin;

  @override
  initState() {
    super.initState();
    _setupAppLifecycleListener();
    _init();
  }

  void _setupAppLifecycleListener() =>
      AppLifecycleListener(onStateChange: (AppLifecycleState state) async => await PushAurora.handleStateChange(state));

  Future<void> _init() async {
    pushAuroraPlugin = Push.instance;

    // Replace "pushAurora" with the actual ID of your application.
    await PushAurora.setApplicationId("pushAurora");

    PushAurora.handleStateChange(AppLifecycleState.resumed);

    pushAuroraPlugin.addOnMessage(_addOnMessageExample);
    pushAuroraPlugin.addOnBackgroundMessage(_addOnBackgroundMessageExample);
    pushAuroraPlugin.addOnNewToken(_addOnNewTokenExample);
    pushAuroraPlugin.addOnNotificationTap(_addOnNotificationTapExample);

    setState(() {});
  }

  void _addOnNotificationTapExample(Map<String?, Object?> notificationData) {
    _pushesList.add(
      PushInfo(
        message: RemoteMessage(data: notificationData),
        source: "Tap",
      ),
    );

    setState(() {});
  }

  void _addOnMessageExample(RemoteMessage push) {
    _pushesList.add(PushInfo(message: push, source: "Foreground"));
    setState(() {});
  }

  void _addOnBackgroundMessageExample(RemoteMessage push) {
    _pushesList.add(PushInfo(message: push, source: "Background"));
    setState(() {});
  }

  void _addOnNewTokenExample(String token) => setState(() {});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      home: Scaffold(
        appBar: AppBar(
          title: const Text('Push Aurora example app'),
          backgroundColor: Colors.black,
          foregroundColor: Colors.white,
        ),
        body: Padding(
          padding: const EdgeInsets.all(16.0),
          child: Column(
            mainAxisAlignment: MainAxisAlignment.start,
            children: [
              const SizedBox(height: 20),
              FutureBuilder<bool>(
                future: pushAuroraPlugin.areNotificationsEnabled(),
                builder: (context, snapshot) {
                  return Row(
                    mainAxisAlignment: MainAxisAlignment.start,
                    children: [
                      SingleChildScrollView(
                        scrollDirection: Axis.horizontal,
                        child: Text(
                          snapshot.data == true
                              ? "Application is receiving push-notifications."
                              : "Application was not able to register.",
                        ),
                      ),
                    ],
                  );
                },
              ),
              FutureBuilder<String?>(
                future: PushAurora.getRegistrationFailureError(),
                builder: (context, snapshot) {
                  if (snapshot.hasData && snapshot.data != null) {
                    return Row(
                      mainAxisAlignment: MainAxisAlignment.start,
                      children: [
                        SingleChildScrollView(
                          scrollDirection: Axis.horizontal,
                          child: Text('Registration error: ${snapshot.data}'),
                        ),
                      ],
                    );
                  } else {
                    return const Row();
                  }
                },
              ),
              Row(
                mainAxisAlignment: MainAxisAlignment.start,
                children: [
                  const Text("RegistrationID: "),
                  Expanded(
                    child: FutureBuilder<String?>(
                      future: pushAuroraPlugin.token,
                      builder: (context, snapshot) => SingleChildScrollView(
                        scrollDirection: Axis.horizontal,
                        child: Text(snapshot.data?.toString() ?? "No token"),
                      ),
                    ),
                  ),
                ],
              ),
              const SizedBox(height: 20),
              Expanded(
                child: ListView.builder(
                  itemCount: _pushesList.length,
                  itemBuilder: (context, index) {
                    final pushInfo = _pushesList[index];
                    return Card(
                      margin: const EdgeInsets.symmetric(vertical: 5, horizontal: 10),
                      child: Padding(
                        padding: const EdgeInsets.all(10.0),
                        child: Column(
                          crossAxisAlignment: CrossAxisAlignment.start,
                          children: [
                            Text(
                              "Source: ${pushInfo.source}",
                              style: const TextStyle(fontSize: 9, fontWeight: FontWeight.bold),
                            ),
                            const SizedBox(height: 5),
                            Text(
                              formatMap(pushInfo.message.data),
                              style: const TextStyle(fontSize: 12, fontWeight: FontWeight.bold),
                            ),
                          ],
                        ),
                      ),
                    );
                  },
                ),
              ),
            ],
          ),
        ),
      ),
    );
  }

  String formatMap(Map<String?, Object?>? data) => (data == null)
      ? 'An error has occurred while push message formatting'
      : data.entries
            .map((entry) {
              return '${entry.key}: ${entry.value}';
            })
            .join(', ');
}

class PushInfo {
  final RemoteMessage message;
  final String source;

  PushInfo({required this.message, required this.source});
}
