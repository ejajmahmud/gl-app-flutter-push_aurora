/**
 * SPDX-FileCopyrightText: 2025 Open Mobile Platform LLC <community@omp.ru>
 * SPDX-License-Identifier: BSD-3-Clause
*/

#include "push_aurora/push_host_handlers.h"

PushHostHandlers::PushHostHandlers(flutter::BinaryMessenger* binary_messenger,
                                   QObject* parent,
                                   std::shared_ptr<MethodChannel> applicationStatusChannel)
    : QObject(parent),
      m_pushFlutterApi(binary_messenger),
      m_pluginController(m_pushFlutterApi, applicationStatusChannel),
      m_notificationTapHandlerService(
          std::make_unique<NotificationTapHandlerService>(QString::fromStdString(aurora::GetApplicationID()),
                                                          QCoreApplication::instance())) {
    spdlog::info("PushHostHandlers initialized");
    connect(m_notificationTapHandlerService.get(), &NotificationTapHandlerService::guiRequested, this,
            &PushHostHandlers::OnNotificationTap);
}

void PushHostHandlers::initializeWithApplicationId(std::string applicationId, std::unique_ptr<MethodResult> result) {
    std::optional<std::string> appIdFromFile = readApplicationId();
    if (appIdFromFile.has_value()) {
        if (applicationId.empty()) {
            spdlog::critical("Application id must not be empty");
            result->Error("-1", "Application id must not be empty");
            return;
        }

        spdlog::debug("New id: {}", applicationId);
        spdlog::debug("Id from file: {}", appIdFromFile.value());

        if (appIdFromFile != applicationId) {
            spdlog::debug("New id, saving");
            saveApplicationId(applicationId);
        } else {
            spdlog::debug("Same id, not saving");
        }

        m_pluginController.setApplicationId(QString::fromStdString(applicationId));
        spdlog::info("Application ID set to: {}", applicationId);
        result->Success();
    } else {
        spdlog::critical("Failed to read applicationId from file");
        result->Error("-1", "Failed to read applicationId from file");
    }
}

std::optional<std::string> PushHostHandlers::readApplicationId() {
    if (!QFile::exists(appIdFilePath)) {
        spdlog::debug("The applicationid file does not exist");
        return "";
    }

    std::ifstream file(appIdFilePath.toStdString());
    if (!file.is_open()) {
        spdlog::critical("Failed to read the applicationid file");
        return std::nullopt;
    }

    std::string appId;
    std::ostringstream oss;
    oss << file.rdbuf();
    appId = oss.str();

    file.close();

    if (appId.empty()) {
        spdlog::critical("The applicationid file is empty");
        return std::nullopt;
    }

    spdlog::debug("Application ID read from file: {}", appId);
    return appId;
}

void PushHostHandlers::saveApplicationId(std::string applicationId) {
    spdlog::debug("Trying to open file: {}", appIdFilePath.toStdString());

    QDir dir = QFileInfo(appIdFilePath).dir();
    if (!dir.exists()) {
        if (!dir.mkpath(".")) {
            spdlog::critical("Failed to create directory: {}", dir.path().toStdString());
            return;
        }
    }

    std::ofstream outFile(appIdFilePath.toStdString());

    if (!outFile.is_open()) {
        spdlog::critical("Failed to open applicationid file for writing");
        return;
    }

    outFile << applicationId;
    outFile.close();

    spdlog::info("Application ID saved to file: {}", applicationId);
    return;
}

void PushHostHandlers::OnNotificationTap(const QVariantMap& pushData) {
    spdlog::debug("Notification tap received");

    EncodableMap encodableMap = QVariantMapToEncodableMap(pushData);

    m_pushFlutterApi.OnNotificationTap(
        encodableMap, []() { spdlog::info("Tap processed successfully."); },
        []([[maybe_unused]] const pigeon::FlutterError& error) { spdlog::critical("Failed to process the tap"); });
}

EncodableMap PushHostHandlers::QVariantMapToEncodableMap(const QVariantMap& variantMap) {
    flutter::EncodableMap encodableMap;
    for (auto it = variantMap.constBegin(); it != variantMap.constEnd(); ++it) {
        const QString& key = it.key();
        const QVariant& value = it.value();

        flutter::EncodableValue encodableValue;
        switch (value.type()) {
            case QVariant::String:
                encodableValue = flutter::EncodableValue(value.toString().toStdString());
                break;
            case QVariant::Int:
            case QVariant::UInt:
            case QVariant::LongLong:
            case QVariant::ULongLong:
                encodableValue = flutter::EncodableValue(value.toLongLong());
                break;
            case QVariant::Double:
                encodableValue = flutter::EncodableValue(value.toDouble());
                break;
            case QVariant::Bool:
                encodableValue = flutter::EncodableValue(value.toBool());
                break;
            case QVariant::Map: {
                encodableValue = QVariantMapToEncodableMap(value.toMap());
                break;
            }
            default:
                spdlog::warn("Unsupported QVariant type: {}", value.typeName());
                continue;
        }

        encodableMap[flutter::EncodableValue(key.toStdString())] = encodableValue;
    }

    spdlog::debug("QVariantMap converted to EncodableMap");
    return encodableMap;
}

void PushHostHandlers::GetToken(std::function<void(pigeon::ErrorOr<std::string> reply)> result) {
    QString token = m_pluginController.registrationId();
    spdlog::debug("Token retrieved: {}", token.toStdString());
    result(pigeon::ErrorOr(token.toStdString()));

    return;
}

void PushHostHandlers::RequestPermission([[maybe_unused]] bool badge,
                                         [[maybe_unused]] bool sound,
                                         [[maybe_unused]] bool alert,
                                         [[maybe_unused]] bool car_play,
                                         [[maybe_unused]] bool critical_alert,
                                         [[maybe_unused]] bool provisional,
                                         [[maybe_unused]] bool provides_app_notification_settings,
                                         [[maybe_unused]] bool announcement,
                                         std::function<void(pigeon::ErrorOr<bool> reply)> result) {
    result(pigeon::ErrorOr(true));
}

void PushHostHandlers::AreNotificationsEnabled(std::function<void(pigeon::ErrorOr<bool> reply)> result) {
    bool areEnabled = m_pluginController.areNotificationsEnabled();
    spdlog::debug("Notifications enabled: {}", areEnabled);
    result(pigeon::ErrorOr(areEnabled));

    return;
}

pigeon::ErrorOr<std::optional<flutter::EncodableMap>> PushHostHandlers::GetNotificationTapWhichLaunchedTerminatedApp() {
    flutter::EncodableMap encMap;
    return pigeon::ErrorOr(std::optional<flutter::EncodableMap>(encMap));
}

void PushHostHandlers::DeleteToken(std::function<void(FlutterErrorOptional reply)> result) {
    result(std::nullopt);
    spdlog::debug("DeleteToken called");
    return;
}

FlutterErrorOptional PushHostHandlers::RegisterForRemoteNotifications() {
    spdlog::debug("RegisterForRemoteNotifications called");
    return std::nullopt;
}

FlutterErrorOptional PushHostHandlers::UnregisterForRemoteNotifications() {
    spdlog::debug("UnregisterForRemoteNotifications called");
    return std::nullopt;
}

FlutterErrorOptional PushHostHandlers::BackgroundFlutterApplicationReady() {
    spdlog::debug("BackgroundFlutterApplicationReady called");
    return std::nullopt;
}

void PushHostHandlers::GetNotificationSettings(
    std::function<void(pigeon::ErrorOr<pigeon::UNNotificationSettings> reply)> result) {
    pigeon::UNNotificationSettings settings;
    result(pigeon::ErrorOr(settings));
    return;
}

void PushHostHandlers::setApplicationStatus(std::string applicationStatus) {
    spdlog::debug("Application status set to: {}", applicationStatus);
    m_pluginController.applicationStatus = applicationStatus;
}

std::optional<std::string> PushHostHandlers::getRegistrationFailureError() {
    std::optional<std::string> error = m_pluginController.getRegistrationFailureError();

    if (error.has_value()) {
        spdlog::error("Registration failure error: {}", error.value());
    }

    return error;
}
