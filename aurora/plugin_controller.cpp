/**
 * SPDX-FileCopyrightText: 2025 Open Mobile Platform LLC <community@omp.ru>
 * SPDX-License-Identifier: BSD-3-Clause
*/

#include "push_aurora/plugin_controller.h"

PluginController::PluginController(pigeon::PushFlutterApi pushFlutterApi,
                                   std::shared_ptr<MethodChannel> applicationStatusChannel,
                                   QObject* parent)
    : QObject(parent),
      m_pushFlutterApi(pushFlutterApi),
      m_packageName(QString::fromStdString(aurora::GetApplicationID())),
      m_processNotificationsOnce(false) {
    m_notificationsClient = new Aurora::PushNotifications::Client(this);
    if (!m_notificationsClient) {
        spdlog::warn("Failed to create notifications client");
        return;
    } else {
        spdlog::info("Notifications client created successfully");
    }

    std::vector<const char*> arguments = aurora::GetDartEntryPointArgs();
    auto guiType = std::find_if(arguments.begin(), arguments.end(),
                                [](const char* argument) { return strcmp("/no-gui", argument) == 0; });

    if (guiType != arguments.end()) {
        this->m_processNotificationsOnce = true;
        spdlog::info("Application started in background mode (no-gui)");
    } else {
        spdlog::info("Application started in foreground mode");
    }

    m_applicationStatusChannel = applicationStatusChannel;
    spdlog::debug("Application status channel initialized");

    connect(m_notificationsClient, &Aurora::PushNotifications::Client::clientInactive,
            [this]() { spdlog::debug("Push Client has not been active for a minute"); });
    connect(m_notificationsClient, &Aurora::PushNotifications::Client::registrationId, this,
            &PluginController::_processRegistrationId);
    connect(m_notificationsClient, &Aurora::PushNotifications::Client::registrationError,
            [this]() { spdlog::critical("Push system have problems with registrationId"); });

    connect(m_notificationsClient, &Aurora::PushNotifications::Client::notifications, this,
            &PluginController::processPushes);
    connect(m_notificationsClient, &Aurora::PushNotifications::Client::pushSystemReadinessChanged,
            [this](bool isReady) {
                if (isReady) {
                    spdlog::info("Push system is ready to receive notifications.");
                } else {
                    spdlog::warn("Push system is not ready.");
                }
            });
}

void PluginController::processPushes(const Aurora::PushNotifications::PushList& pushList) {
    spdlog::info("Processing {} push notifications", pushList.size());

    for (const auto& push : pushList) {
        QJsonDocument jsonDocument = QJsonDocument::fromJson(push.data.toUtf8());
        QString notifyType = jsonDocument.object().value("mtype").toString();

        if (notifyType == QStringLiteral("action")) {
            spdlog::debug("Skipping action notification");
            continue;
        }

        pigeon::RemoteMessage remoteMessage = pushAsRemoteMessage(push);

        if (applicationStatus == "resumed") {
            m_pushFlutterApi.OnMessage(
                remoteMessage, []() { spdlog::info("Foreground message processed successfully."); },
                []([[maybe_unused]] const pigeon::FlutterError& error) {
                    spdlog::critical("Failed to process foreground message");
                });
        } else {
            m_pushFlutterApi.OnBackgroundMessage(
                remoteMessage, []() { spdlog::info("Background message processed successfully."); },
                []([[maybe_unused]] const pigeon::FlutterError& error) {
                    spdlog::critical("Failed to process background message");
                });

            showSystemNotification(push);
        }
    }

    // If the process was started to process background notifications
    if (m_processNotificationsOnce) {
        spdlog::info("Background notification processing complete");
        FlutterAuroraExit(0);
    }
}

pigeon::RemoteMessage PluginController::pushAsRemoteMessage(const Aurora::PushNotifications::Push& push) {
    std::string title = push.title.toStdString();
    std::string body = push.message.toStdString();

    pigeon::Notification notification(&title, &body);

    EncodableMap encodableMapPushData = pushDataAsEncodableMap(push);

    pigeon::RemoteMessage remoteMessage(&notification, &encodableMapPushData);

    return remoteMessage;
}

EncodableMap PluginController::pushDataAsEncodableMap(const Aurora::PushNotifications::Push& push) {
    EncodableMap pushData;
    pushData.emplace(std::make_pair(EncodableValue("data"), EncodableValue(push.data.toStdString())));
    pushData.emplace(std::make_pair(EncodableValue("title"), EncodableValue(push.title.toStdString())));
    pushData.emplace(std::make_pair(EncodableValue("message"), EncodableValue(push.message.toStdString())));
    pushData.emplace(std::make_pair(EncodableValue("action"), EncodableValue(push.action.toStdString())));
    pushData.emplace(std::make_pair(EncodableValue("image"), EncodableValue(push.image.toStdString())));
    pushData.emplace(std::make_pair(EncodableValue("sound"), EncodableValue(push.sound.toStdString())));
    pushData.emplace(
        std::make_pair(EncodableValue("categoryId"), EncodableValue(static_cast<int64_t>(push.categoryId))));

    return pushData;
}

void PluginController::showSystemNotification(const Aurora::PushNotifications::Push& push) {
    spdlog::debug("Creating system notification for push");

    QVariantMap pushData;
    pushData["title"] = push.title;
    pushData["message"] = push.message;
    pushData["action"] = push.action;
    pushData["categoryId"] = push.categoryId;
    pushData["data"] = push.data;
    pushData["image"] = push.image;
    pushData["sound"] = push.sound;

    auto defaultAction = Notification::remoteAction(
        QStringLiteral("default"), QStringLiteral(""), m_packageName,
        QStringLiteral("/ru/aurora/NotificationTapHandler"), QStringLiteral("ru.aurora.NotificationTapHandler"),
        QStringLiteral("handleNotificationTap"), QVariantList{QVariant::fromValue(pushData)});

    Notification notification;
    notification.setSummary(push.title);
    notification.setBody(push.message);
    notification.setIsTransient(false);
    notification.setItemCount(1);
    notification.setHintValue("x-nemo-feedback", "sms_exists");
    notification.setRemoteAction(defaultAction);
    notification.setUrgency(Notification::Urgency::Critical);
    notification.publish();
}

void PluginController::setApplicationId(const QString& applicationId) {
    if (applicationId.isEmpty()) {
        spdlog::warn("Empty application id, ignored");
        return;
    }

    if (!m_notificationsClient) {
        spdlog::critical("m_notificationsClient is nullptr!");
        return;
    }

    auto currentId = m_notificationsClient->applicationId();

    if (currentId == applicationId) {
        spdlog::warn("Already this app ID");
        return;
    }

    m_notificationsClient->setApplicationId(applicationId);
    m_notificationsClient->registrate();
    spdlog::info("Application ID set to: {}", applicationId.toStdString());
}

QString PluginController::registrationId() const {
    return m_registrationId;
}

void PluginController::_processRegistrationId(const QString& registrationId) {
    if (registrationId == m_registrationId) {
        spdlog::info("Already this ID, ignoring call.");
        return;
    }

    m_registrationId = registrationId;
    spdlog::info("New registration ID received: {}", registrationId.toStdString());

    const std::string& token_arg = registrationId.toStdString();

    m_pushFlutterApi.OnNewToken(
        token_arg, []() { spdlog::info("New token processed."); },
        []([[maybe_unused]] const pigeon::FlutterError& error) { spdlog::critical("New token processing error."); });
}

bool PluginController::areNotificationsEnabled() {
    if (!m_notificationsClient) {
        spdlog::critical("m_notificationsClient is nullptr!");
        return false;
    }

    bool isReady = m_notificationsClient->isPushSystemReady();
    spdlog::debug("Push system readiness: {}", isReady ? "Ready" : "Not Ready");
    return isReady;
}

std::optional<std::string> PluginController::getRegistrationFailureError() {
    if (!m_notificationsClient) {
        spdlog::critical("m_notificationsClient is nullptr!");
        return "-1: Push client is null!";
    }

    int errorCode = m_notificationsClient->error();
    if (errorCode == 0) {
        return std::nullopt;
    }

    QString errorMessage = m_notificationsClient->errorMessage();

    std::string errorMessageStr = errorMessage.toStdString();
    spdlog::error("Registration failure: code={}, message={}", errorCode, errorMessageStr);
    return std::to_string(errorCode) + ": " + errorMessageStr;
}
