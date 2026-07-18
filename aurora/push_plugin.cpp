/**
 * SPDX-FileCopyrightText: 2025 Open Mobile Platform LLC <community@omp.ru>
 * SPDX-License-Identifier: BSD-3-Clause
*/

#include "push_aurora/push_plugin.h"

namespace Channels {
constexpr auto PushAuroraPluginChannel = "push_aurora_plugin_channel";
}

namespace Methods {
constexpr auto AppStatus = "change_application_status";
constexpr auto GetErrorMessage = "get_error_message";
constexpr auto SetApplicationID = "set_application_id";
}  // namespace Methods

void PushPlugin::RegisterWithRegistrar(flutter::PluginRegistrar* registrar) {
    spdlog::set_level(spdlog::level::critical);  // Set global log level to critical messages
#ifdef DEBUG_BUILD
    // Uncomment the following line during the development
    // spdlog::set_level(spdlog::level::debug); // Set global log level to debug
#endif
    auto binary_messenger = registrar->messenger();

    auto pushAuroraPluginChannel = std::make_shared<MethodChannel>(
        registrar->messenger(), Channels::PushAuroraPluginChannel, &flutter::StandardMethodCodec::GetInstance());

    auto plugin = std::unique_ptr<PushPlugin>(new PushPlugin(binary_messenger, std::move(pushAuroraPluginChannel)));

    registrar->AddPlugin(std::move(plugin));
    spdlog::info("PushPlugin registered successfully");
}

PushPlugin::PushPlugin(flutter::BinaryMessenger* binary_messenger,
                       std::shared_ptr<MethodChannel> pushAuroraPluginChannel)
    : m_pushAuroraPluginChannel(std::move(pushAuroraPluginChannel)),
      m_pushHostHandlers(nullptr),
      binaryMessenger(binary_messenger) {
    registerMethodHandler();
}

void PushPlugin::registerMethodHandler() {
    m_pushAuroraPluginChannel->SetMethodCallHandler(
        [this](const MethodCall& call, std::unique_ptr<MethodResult> result) {
            std::string methodName = call.method_name();
            spdlog::debug("Received method call: {}", methodName);

            if (methodName.compare(Methods::AppStatus) == 0) {
                updateApplicationStatus(call, std::move(result));
            } else if (methodName.compare(Methods::SetApplicationID) == 0) {
                setApplicationId(call, std::move(result));
            } else if (methodName.compare(Methods::GetErrorMessage) == 0) {
                std::optional<std::string> registrationError = m_pushHostHandlers->getRegistrationFailureError();
                if (registrationError.has_value()) {
                    result->Success(registrationError.value());
                } else {
                    result->Success(nullptr);
                }
            } else {
                spdlog::warn("Unknown method call: {}", methodName);
                result->Success();
            }
        });
    spdlog::info("Method handlers registered successfully");
}

void PushPlugin::setApplicationId(const MethodCall& call, std::unique_ptr<MethodResult> result) {
    auto args = std::get_if<EncodableMap>(call.arguments());
    if (args == nullptr) {
        spdlog::error("Invalid arguments for setApplicationId");
        result->Error("-1", "Must provide application id value");
        return;
    }

    auto applicationIdKey = EncodableValue("applicationId");
    auto applicationIdPair = args->find(applicationIdKey);
    if (applicationIdPair == args->end()) {
        spdlog::error("applicationId key not found in arguments");
        result->Error("-1", "applicationId key is not found");
        return;
    }

    auto applicationIdValue = args->at(applicationIdKey);
    if (!std::holds_alternative<std::string>(applicationIdValue)) {
        spdlog::error("applicationId value is not a string");
        result->Error("-1", "applicationId value must be string");
        return;
    }
    std::string applicationId = std::get<std::string>(applicationIdValue);

    spdlog::info("Setting up PushHostApi");
    m_pushHostHandlers = std::make_unique<PushHostHandlers>(binaryMessenger);
    pigeon::PushHostApi::SetUp(binaryMessenger, m_pushHostHandlers.get());

    spdlog::debug("Setting application ID: {}", applicationId);
    m_pushHostHandlers->initializeWithApplicationId(applicationId, std::move(result));
    return;
}

void PushPlugin::updateApplicationStatus(const MethodCall& call, std::unique_ptr<MethodResult> result) {
    auto args = std::get_if<EncodableMap>(call.arguments());
    if (args == nullptr) {
        spdlog::error("Invalid arguments for updateApplicationStatus");
        result->Error("-1", "Must provide application status value");
        return;
    }

    auto applicationStatusKey = EncodableValue("applicationStatus");
    auto applicationStatusPair = args->find(applicationStatusKey);
    if (applicationStatusPair == args->end()) {
        spdlog::error("applicationStatus key not found in arguments");
        result->Error("-1", "applicationStatus key is not found");
        return;
    }

    auto applicationStatusValue = args->at(applicationStatusKey);
    if (!std::holds_alternative<std::string>(applicationStatusValue)) {
        spdlog::error("applicationStatus value is not a string");
        result->Error("-1", "applicationStatus value must be string");
        return;
    }
    std::string applicationStatusString = std::get<std::string>(applicationStatusValue);

    spdlog::debug("Updating application status to: {}", applicationStatusString);
    m_pushHostHandlers->setApplicationStatus(applicationStatusString);
    result->Success();
}
