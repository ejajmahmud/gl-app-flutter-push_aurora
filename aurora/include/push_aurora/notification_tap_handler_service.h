/**
 * SPDX-FileCopyrightText: 2025 Open Mobile Platform LLC <community@omp.ru>
 * SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef NOTIFICATION_TAP_HANDLER_SERVICE_H
#define NOTIFICATION_TAP_HANDLER_SERVICE_H

#include <QtDBus/QDBusAbstractAdaptor>
#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusConnectionInterface>
#include <QtGui/QGuiApplication>

#include "spdlog/spdlog.h"

// Service to handle notification tap events via D-Bus
class NotificationTapHandlerService : public QDBusAbstractAdaptor {
    Q_OBJECT

    // D-Bus interface name
    Q_CLASSINFO("D-Bus Interface", "ru.aurora.NotificationTapHandler")

public:
    // Constructor: initializes the service with a D-Bus service name
    explicit NotificationTapHandlerService(QString dbusServiceStr, QObject* parent = nullptr);
    ~NotificationTapHandlerService() override;

    static bool isRegistered(const QString& dbusServiceStr);
signals:
    // Emitted when a GUI request is triggered by a notification tap
    void guiRequested(const QVariantMap& pushData);

public slots:
    // Handles the notification tap event with provided push data
    void handleNotificationTap(const QVariantMap& pushData);

private:
    // Stores the D-Bus service name
    QString m_dbusServiceStr;
};

#endif  // NOTIFICATION_TAP_HANDLER_SERVICE_H
