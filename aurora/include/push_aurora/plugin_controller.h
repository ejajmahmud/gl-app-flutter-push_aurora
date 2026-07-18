/**
 * SPDX-FileCopyrightText: 2025 Open Mobile Platform LLC <community@omp.ru>
 * SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef PLUGIN_CONTROLLER_H
#define PLUGIN_CONTROLLER_H

#include <flutter/flutter_aurora.h>
#include <nemonotifications-qt5/notification.h>
#include <push_client.h>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <cstdlib>
#include <cstring>

#include "flutter/flutter_aurora_capi.h"
#include "push_api.g.h"
#include "push_aurora/flutter_method_channel_types.h"
#include "spdlog/spdlog.h"

// Controller for managing push system operations
class PluginController : public QObject {
    Q_OBJECT
public:
    PluginController(pigeon::PushFlutterApi pushFlutterApi,
                     std::shared_ptr<MethodChannel> applicationStatusChannel,
                     QObject* parent = nullptr);

    // Returns the current registration ID for push notifications
    QString registrationId() const;

    // Sets the application ID for push notifications
    void setApplicationId(const QString& applicationId);

    // Checks if notifications are enabled
    bool areNotificationsEnabled();

    // Returns last known registration error message
    std::optional<std::string> getRegistrationFailureError();

    // Current application status (AppLifeCycleState) for background or foreground notifications
    std::string applicationStatus = "Not initialized yet";

private:
    // API for communicating with the Flutter side
    pigeon::PushFlutterApi m_pushFlutterApi;

    // Processes a list of foreground or background push notifications
    void processPushes(const Aurora::PushNotifications::PushList& pushList);

    // Displays a system notification for a single push
    void showSystemNotification(const Aurora::PushNotifications::Push& push);

    // Converts a push notification to a RemoteMessage object
    pigeon::RemoteMessage pushAsRemoteMessage(const Aurora::PushNotifications::Push& push);

    // Converts push data to an EncodableMap for Flutter communication
    EncodableMap pushDataAsEncodableMap(const Aurora::PushNotifications::Push& push);

    // Handles the registration ID received from the push service
    void _processRegistrationId(const QString& registrationId);

    // Pointer to the push notifications client, responsible for managing communication with the push service.
    Aurora::PushNotifications::Client* m_notificationsClient;

    // Stores the current registration ID for push notifications.
    QString m_registrationId;

    // Stores the package name of the application, which may be required for push notification configuration.
    QString m_packageName;

    // Shared pointer to the method channel used for communicating application status to Flutter.
    std::shared_ptr<MethodChannel> m_applicationStatusChannel;

    // Flag to control whether notifications should be processed only once.
    bool m_processNotificationsOnce;
};

#endif  // PLUGIN_CONTROLLER_H
