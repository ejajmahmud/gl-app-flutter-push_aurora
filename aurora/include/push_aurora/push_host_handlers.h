/**
 * SPDX-FileCopyrightText: 2025 Open Mobile Platform LLC <community@omp.ru>
 * SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef PUSH_HOST_HANDLERS_H
#define PUSH_HOST_HANDLERS_H

#include <auroraapp.h>
#include <flutter/flutter_aurora.h>
#include <QObject>
#include <QtCore/QCoreApplication>
#include <QtCore/QString>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

#include "push_api.g.h"
#include "push_aurora/notification_tap_handler_service.h"
#include "push_aurora/plugin_controller.h"
#include "spdlog/spdlog.h"

typedef std::optional<pigeon::FlutterError> FlutterErrorOptional;

// Handles push notification-related operations
class PushHostHandlers : public QObject, public pigeon::PushHostApi {
    Q_OBJECT
public:
    PushHostHandlers(flutter::BinaryMessenger* binary_messenger,
                     QObject* parent = nullptr,
                     std::shared_ptr<MethodChannel> applicationStatusChannel = nullptr);

    // Returns the application registration id
    void GetToken(std::function<void(pigeon::ErrorOr<std::string> reply)> result);

    // Sets the application status (AppLifeCycleState) for background or foreground notifications
    void setApplicationStatus(std::string applicationStatus);

    // Returns the last known registration error message
    std::optional<std::string> getRegistrationFailureError();

    // Registers the application for receiving push notifications
    void initializeWithApplicationId(std::string applicationId, std::unique_ptr<MethodResult> result);

    pigeon::ErrorOr<std::optional<EncodableMap>> GetNotificationTapWhichLaunchedTerminatedApp();
    void DeleteToken([[maybe_unused]] std::function<void(FlutterErrorOptional reply)> result);
    FlutterErrorOptional RegisterForRemoteNotifications();
    FlutterErrorOptional UnregisterForRemoteNotifications();
    FlutterErrorOptional BackgroundFlutterApplicationReady();
    void RequestPermission([[maybe_unused]] bool badge,
                           [[maybe_unused]] bool sound,
                           [[maybe_unused]] bool alert,
                           [[maybe_unused]] bool car_play,
                           [[maybe_unused]] bool critical_alert,
                           [[maybe_unused]] bool provisional,
                           [[maybe_unused]] bool provides_app_notification_settings,
                           [[maybe_unused]] bool announcement,
                           std::function<void(pigeon::ErrorOr<bool> reply)> result);
    void GetNotificationSettings(
        [[maybe_unused]] std::function<void(pigeon::ErrorOr<pigeon::UNNotificationSettings> reply)> result);
    void AreNotificationsEnabled(std::function<void(pigeon::ErrorOr<bool> reply)> result);

    std::string applicationStatus;

private:
    pigeon::PushFlutterApi m_pushFlutterApi;
    PluginController m_pluginController;
    std::unique_ptr<NotificationTapHandlerService> m_notificationTapHandlerService;

    EncodableMap QVariantMapToEncodableMap(const QVariantMap& variantMap);
    void OnNotificationTap(const QVariantMap& pushData);

    // Reads application id from file
    std::optional<std::string> readApplicationId();

    // Saves application id to file
    void saveApplicationId(std::string applicationId);

    // File path for storing the application ID
    QString appIdFilePath = Aurora::Application::filesDir(false).absolutePath() + "/PushNotificationsApplicationId";
};

#endif  // PUSH_HOST_HANDLERS_H
