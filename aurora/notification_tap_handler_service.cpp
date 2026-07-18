/**
 * SPDX-FileCopyrightText: 2025 Open Mobile Platform LLC <community@omp.ru>
 * SPDX-License-Identifier: BSD-3-Clause
*/

#include "push_aurora/notification_tap_handler_service.h"

const QString dbusPathStr = QStringLiteral("/ru/aurora/NotificationTapHandler");
const QString dbusIfaceStr = QStringLiteral("ru.aurora.NotificationTapHandler");
const QString dbusMethodStr = QStringLiteral("handleNotificationTap");

NotificationTapHandlerService::NotificationTapHandlerService(QString dbusServiceStr, QObject* parent)
    : QDBusAbstractAdaptor(parent), m_dbusServiceStr(dbusServiceStr) {
    setAutoRelaySignals(true);

    QDBusConnection dbus = QDBusConnection::sessionBus();
    if (!isRegistered(dbusServiceStr)) {
        bool success = dbus.registerService(dbusServiceStr);
        if (!success) {
            spdlog::error("Failed to register D-Bus service: {}", dbusServiceStr.toStdString());
            qApp->quit();
            return;
        } else {
            spdlog::info("Successfully registered D-Bus service: {}", dbusServiceStr.toStdString());
        }
        success = dbus.registerObject(dbusPathStr, this, QDBusConnection::ExportAllSlots);
        if (!success) {
            spdlog::error("Failed to register D-Bus object at path: {}", dbusPathStr.toStdString());
            qApp->quit();
            return;
        } else {
            spdlog::info("Successfully registered D-Bus object at path: {}", dbusPathStr.toStdString());
        }
    }
}

NotificationTapHandlerService::~NotificationTapHandlerService() {
    QDBusConnection dbus = QDBusConnection::sessionBus();
    dbus.unregisterObject(dbusPathStr);
    dbus.unregisterService(m_dbusServiceStr);
    spdlog::info("Unregistered D-Bus service and object: {}", m_dbusServiceStr.toStdString());
}

bool NotificationTapHandlerService::isRegistered(const QString& dbusServiceStr) {
    return QDBusConnection::sessionBus().interface()->isServiceRegistered(dbusServiceStr);
}

void NotificationTapHandlerService::handleNotificationTap(const QVariantMap& pushData) {
    spdlog::debug("Tap was handled");
    emit guiRequested(pushData);
}
