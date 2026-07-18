/**
 * SPDX-FileCopyrightText: 2025 Open Mobile Platform LLC <community@omp.ru>
 * SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef FLUTTER_PLUGIN_PUSH_PLUGIN_H
#define FLUTTER_PLUGIN_PUSH_PLUGIN_H

#include <flutter/flutter_aurora.h>
#include <flutter/plugin_registrar.h>
#include <QDir>

#include "push_api.g.h"
#include "push_aurora/globals.h"
#include "push_aurora/push_host_handlers.h"
#include "spdlog/spdlog.h"

// Flutter plugin for handling push notifications
class PLUGIN_EXPORT PushPlugin final : public flutter::Plugin {
public:
    // Registers the plugin with the Flutter registrar
    static void RegisterWithRegistrar(flutter::PluginRegistrar* registrar);

private:
    PushPlugin(flutter::BinaryMessenger* binary_messenger, std::shared_ptr<MethodChannel> pushAuroraPluginChannel);

    // Registers method handlers for Flutter method calls
    void registerMethodHandler();

    // Updates the application status based on the method call
    void updateApplicationStatus(const MethodCall& call, std::unique_ptr<MethodResult> result);

    // Sets the application ID based on the method call
    void setApplicationId(const MethodCall& call, std::unique_ptr<MethodResult> result);

    // Method channel for communication with Flutter
    std::shared_ptr<MethodChannel> m_pushAuroraPluginChannel;

    // Handles push notification-related operations
    std::unique_ptr<PushHostHandlers> m_pushHostHandlers;

    flutter::BinaryMessenger* binaryMessenger;
};

#endif  // FLUTTER_PLUGIN_PUSH_PLUGIN_H
